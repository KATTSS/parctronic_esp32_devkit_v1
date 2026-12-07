"""Построить графики измерений багажника и телеметрии салона из CSV."""

import argparse
import csv
from dataclasses import dataclass
from pathlib import Path
from datetime import datetime

from matplotlib.collections import LineCollection
from matplotlib.figure import Figure


REQUIRED_COLUMNS = {"sensor", "last_distance_cm", "status", "time_s"}
SALON_COLUMNS = {"time_ms", "received_level", "applied_level", "link_lost", "buzzer_hz"}
SENSOR_IDS = range(1, 7)
VALID = 1

# Пороги и время актуальности из lib/Parktronic/Parktronic.h.
DISTANCE_LIMITS_CM = (150, 100, 70, 50, 35)
RELEASE_LIMITS_CM = (0, 155, 105, 75, 55, 40)
MAX_LEVEL = len(DISTANCE_LIMITS_CM)
STALE_AFTER_MS = 1200
LEVEL_COLORS = ("#546574", "#137347", "#2462a1", "#7652a0", "#ad4b05", "#b91c3c")


@dataclass
class Reading:
    time_ms: int
    sensor: int
    distance_cm: int
    status: int


def level_for_distance(distance_cm: int) -> int:
    return sum(distance_cm <= limit for limit in DISTANCE_LIMITS_CM)


@dataclass
class SensorState:
    distance_cm: int = 0
    last_good_ms: int | None = None
    last_attempt_ms: int | None = None
    level: int = 0
    lower_candidate: int = 0
    lower_count: int = 0

    def update(self, reading: Reading) -> None:
        now = reading.time_ms
        if self.last_attempt_ms is None:
            # Если CSV начинается с пропуска, предыдущее расстояние есть в логе,
            # но время его измерения неизвестно.
            self.distance_cm = reading.distance_cm
            if self.distance_cm:
                self.level = level_for_distance(self.distance_cm)
        elif now - self.last_attempt_ms > STALE_AFTER_MS:
            self.lower_count = 0
        self.last_attempt_ms = now

        if reading.status != VALID:
            self.lower_count = 0
            return

        self.distance_cm = reading.distance_cm
        self.last_good_ms = now
        candidate = level_for_distance(self.distance_cm)
        if candidate >= self.level:
            self.level = candidate
            self.lower_count = 0
        elif self.distance_cm <= RELEASE_LIMITS_CM[self.level]:
            self.lower_count = 0
        else:
            self.lower_count = self.lower_count + 1 if candidate == self.lower_candidate else 1
            self.lower_candidate = candidate
            if self.lower_count >= 2:
                self.level = candidate
                self.lower_count = 0

    def contributes(self, now: int) -> bool:
        fresh = self.last_good_ms is not None and now - self.last_good_ms <= STALE_AFTER_MS
        return fresh or self.level == MAX_LEVEL


@dataclass
class Decision:
    level: int
    distance_cm: int | None


def replay(readings: list[Reading]) -> list[Decision]:
    sensors = {sensor: SensorState() for sensor in SENSOR_IDS}
    decisions = []
    for reading in readings:
        sensors[reading.sensor].update(reading)
        active = [state for state in sensors.values() if state.contributes(reading.time_ms)]
        level = max((state.level for state in active), default=0)
        # В пакет попадает максимум уровней. При равенстве для графика
        # показываем меньшее расстояние среди датчиков с этим уровнем.
        distance = min((state.distance_cm for state in active if state.level == level), default=None)
        decisions.append(Decision(level, distance))
    return decisions


def load_readings(path: Path) -> list[Reading] | None:
    """Вернуть None для CSV с другой схемой столбцов."""
    with path.open(encoding="utf-8-sig", newline="") as stream:
        reader = csv.DictReader(stream)
        if not REQUIRED_COLUMNS.issubset(reader.fieldnames or ()):
            return None

        readings = []
        for row in reader:
            try:
                reading = Reading(
                    time_ms=round(float(row["time_s"]) * 1000),
                    sensor=int(row["sensor"]),
                    distance_cm=int(row["last_distance_cm"]),
                    status=int(row["status"]),
                )
            except (TypeError, ValueError, OverflowError) as exc:
                raise ValueError(f"{path.name}, строка {reader.line_num}: некорректные данные") from exc

            if reading.sensor not in SENSOR_IDS or reading.status not in range(4):
                raise ValueError(f"{path.name}, строка {reader.line_num}: неверный датчик или статус")
            if reading.distance_cm not in range(20, 401) and (
                reading.distance_cm != 0 or reading.status == VALID
            ):
                raise ValueError(f"{path.name}, строка {reader.line_num}: неверное расстояние")
            if reading.time_ms < (readings[-1].time_ms if readings else 0):
                raise ValueError(f"{path.name}, строка {reader.line_num}: время идёт назад")
            readings.append(reading)

    if not readings:
        raise ValueError(f"{path.name}: CSV не содержит замеров")
    return readings


def save_figure(figure: Figure, path: Path, output_dir: Path | None) -> Path:
    if output_dir is None:
        output_dir = path.parent / f"imgs_{datetime.now():%d.%m.%y}"
    output_dir.mkdir(parents=True, exist_ok=True)
    output = output_dir / f"{path.stem}.png"
    figure.savefig(output, dpi=170, facecolor="white")
    return output


def plot(path: Path, readings: list[Reading], output_dir: Path | None = None) -> Path:
    times = [reading.time_ms / 1000 for reading in readings]
    decisions = replay(readings)
    figure = Figure(figsize=(11, 6.5), layout="constrained")
    axis = figure.subplots()
    figure.suptitle(path.stem, fontsize=14, fontweight="bold")

    top = max(175, max(reading.distance_cm for reading in readings) + 10)
    boundaries = (20, *reversed(DISTANCE_LIMITS_CM), top)
    centers = []
    for warning, (lower, upper) in zip(reversed(range(MAX_LEVEL + 1)), zip(boundaries, boundaries[1:])):
        axis.axhspan(lower, upper, color=LEVEL_COLORS[warning], alpha=0.13, zorder=0)
        centers.append((lower + upper) / 2)
    zones = axis.secondary_yaxis("right")
    zones.set_yticks(centers, [str(warning) for warning in reversed(range(MAX_LEVEL + 1))])
    zones.set_ylabel("Уровень по порогам расстояния")
    zones.tick_params(length=0, pad=7)
    for label, color in zip(zones.get_yticklabels(), reversed(LEVEL_COLORS)):
        label.set_color(color)
        label.set_fontweight("bold")

    for sensor in SENSOR_IDS:
        indices = [i for i, reading in enumerate(readings) if reading.sensor == sensor]
        if indices:
            axis.plot(
                [times[i] for i in indices],
                [readings[i].distance_cm if readings[i].status == VALID else float("nan") for i in indices],
                ".-", color=f"C{sensor - 1}", linewidth=0.8, markersize=2.3, alpha=0.7,
                label=f"Датчик {sensor}",
            )

    # Тёмная обводка отделяет выбранное расстояние от линий замеров.
    # Цвет горизонтального участка соответствует уровню в пакете по реконструкции.
    axis.step(
        times, [decision.distance_cm for decision in decisions], where="post",
        color="#1e2430", linewidth=3.4, alpha=0.30, zorder=4,
        label="Выбранное расстояние (цвет линии — расчётный уровень)",
    )
    segments = []
    colors = []
    for start, end, decision in zip(times, times[1:], decisions):
        if decision.distance_cm is not None:
            segments.append([(start, decision.distance_cm), (end, decision.distance_cm)])
            colors.append(LEVEL_COLORS[decision.level])
    axis.add_collection(LineCollection(segments, colors=colors, linewidths=1.9, alpha=0.40, zorder=5))
    if decisions[-1].distance_cm is not None:
        axis.scatter(times[-1], decisions[-1].distance_cm, s=12, alpha=0.45, zorder=5,
                     color=LEVEL_COLORS[decisions[-1].level], edgecolors="#1e2430", linewidths=0.6)
    if not any(reading.status == VALID for reading in readings):
        axis.text(0.5, 0.96, "Нет достоверных замеров расстояния",
                  transform=axis.transAxes, ha="center", va="top", fontsize=10)

    thresholds = tuple(reversed(DISTANCE_LIMITS_CM))
    axis.set_yticks((20, *thresholds, *range(200, top, 50)))
    axis.set_ylim(18, top)
    axis.set_xlim(0, times[-1] if times[-1] > 0 else 1)
    axis.set_xlabel("Время, с")
    axis.set_ylabel("Расстояние, см")
    axis.grid(color="#616b79", alpha=0.2, linewidth=0.6)
    axis.set_axisbelow(True)
    axis.spines["top"].set_visible(False)
    axis.legend(loc="lower center", bbox_to_anchor=(0.5, 1), ncol=4, fontsize=8, frameon=False)

    return save_figure(figure, path, output_dir)


def plot_salon(path: Path, output_dir: Path | None) -> Path | None:
    with path.open(encoding="utf-8-sig", newline="") as stream:
        reader = csv.DictReader(stream)
        if not SALON_COLUMNS.issubset(reader.fieldnames or ()):
            return None

        samples = []
        for row in reader:
            try:
                time_ms = int(row["time_ms"])
                received = int(row["received_level"]) if row["received_level"] != "" else None
                applied = int(row["applied_level"])
                lost = int(row["link_lost"])
                frequency = int(row["buzzer_hz"])
            except (TypeError, ValueError) as exc:
                raise ValueError(f"{path.name}, строка {reader.line_num}: некорректные данные салона") from exc
            if (time_ms < (samples[-1][0] if samples else 0)
                    or applied not in range(6) or (received is not None and received not in range(6))
                    or lost not in (0, 1) or frequency < 0):
                raise ValueError(f"{path.name}, строка {reader.line_num}: неверные данные салона")
            samples.append((time_ms, received, applied, lost, frequency))

    if not samples:
        raise ValueError(f"{path.name}: CSV не содержит записей салона")

    milliseconds, received, applied, lost, frequency = zip(*samples)
    times = [(time_ms - milliseconds[0]) / 1000 for time_ms in milliseconds]
    figure = Figure(figsize=(11, 6.5), layout="constrained")
    level_axis, link_axis, buzzer_axis = figure.subplots(3, 1, sharex=True)
    figure.suptitle(path.stem, fontsize=14, fontweight="bold")
    level_axis.step(times, applied, where="post", color="#2462a1", label="Применённый уровень")
    received_points = [(time, level) for time, level in zip(times, received) if level is not None]
    if received_points:
        received_times, received_levels = zip(*received_points)
        level_axis.scatter(received_times, received_levels, s=6, color="#ad4b05",
                           alpha=0.55, label="Полученный уровень")
    level_axis.set(yticks=range(6), ylabel="Уровень", ylim=(-0.25, 5.25))
    level_axis.legend(loc="upper right", fontsize=8)
    link_axis.step(times, lost, where="post", color="#7652a0")
    link_axis.set_yticks([0, 1], ["Есть связь", "Нет связи"])
    link_axis.set_ylim(-0.2, 1.2)
    buzzer_axis.step(times, frequency, where="post", color="#137347")
    buzzer_axis.set(ylabel="Частота зуммера, Гц", xlabel="Время от начала записи, с")
    buzzer_axis.set_xlim(0, times[-1] or 1)
    for axis in (level_axis, link_axis, buzzer_axis):
        axis.grid(axis="y", alpha=0.25)
    return save_figure(figure, path, output_dir)


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output-dir", type=Path, help="Папка для графиков")
    parser.add_argument("paths", nargs="+", type=Path, metavar="CSV_ИЛИ_ПАПКА")
    args = parser.parse_args()
    created = 0
    skipped = 0
    for path in args.paths:
        directory = path.is_dir()
        sources = sorted(path.glob("*.csv")) if directory else [path]
        for source in sources:
            try:
                readings = load_readings(source)
                output = (plot(source, readings, args.output_dir) if readings is not None
                          else plot_salon(source, args.output_dir))
                if output is None:
                    if directory:
                        skipped += 1
                        continue
                    raise ValueError(f"{source.name}: неизвестный формат CSV багажника или салона")
            except (OSError, UnicodeError, ValueError, csv.Error) as exc:
                parser.exit(1, f"{exc}\n")
            print(f"Сохранено {output.resolve()}")
            created += 1
    if skipped:
        print(f"CSV другого формата пропущено: {skipped}")
    if not created:
        parser.exit(1, "CSV багажника или салона не найдены.\n")


if __name__ == "__main__":
    main()
