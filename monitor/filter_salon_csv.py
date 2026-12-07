from datetime import datetime
from pathlib import Path

from platformio.device.monitor.filters.base import DeviceMonitorFilterBase


class SalonCsv(DeviceMonitorFilterBase):
    NAME = "salon_csv"
    PREFIX = "[I][SALON_CSV] "
    COLUMNS = (
        "time_ms", "rx_ms", "session", "sequence", "received_level", "accepted",
        "applied_level", "link_lost", "buzzer_hz", "close_target_reminder",
    )

    def __init__(self, options=None):
        super().__init__(options)
        self._partial_line = ""
        self._path = None

    def __call__(self):
        # A reconnected serial port starts a new recording.
        self._partial_line = ""
        self._path = None
        return self

    def rx(self, text):
        lines = (self._partial_line + text).split("\n")
        self._partial_line = lines.pop()
        rows = [line[len(self.PREFIX):].rstrip("\r")
                for line in lines if line.startswith(self.PREFIX)]
        if not rows:
            return text

        if self._path is None:
            directory = Path(self.project_dir or ".") / "logs"
            directory.mkdir(exist_ok=True)
            stamp = datetime.now().strftime("%y%m%d-%H%M%S-%f")
            self._path = directory / f"salon-{stamp}.csv"
            with self._path.open("x", encoding="utf-8") as stream:
                stream.write(",".join(self.COLUMNS) + "\n")
            print(f"--- Logging salon CSV to {self._path.resolve()}")

        with self._path.open("a", encoding="utf-8") as stream:
            for row in rows:
                # The previous salon firmware had no reminder field.
                if row.count(",") == len(self.COLUMNS) - 2:
                    row += ","
                if row.count(",") == len(self.COLUMNS) - 1:
                    stream.write(row + "\n")
        return text
