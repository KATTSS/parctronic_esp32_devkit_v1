#set text(hyphenate: false)
#set par(first-line-indent: 0pt, justify: false, leading: 16.1pt)

// Позиции блоков на титульном листе по образцу Word.
#block(width: 100%, height: 100%)[
  #place(top + center, dy: 2.7pt)[Министерство образования Республики Беларусь]
  #place(top + center, dy: 34.9pt)[Учреждение образования]
  #place(top + center, dy: 57pt, align(center)[
    БЕЛОРУССКИЙ ГОСУДАРСТВЕННЫЙ УНИВЕРСИТЕТ \
    ИНФОРМАТИКИ И РАДИОЭЛЕКТРОНИКИ
  ])

  #place(top + left, dy: 105.3pt)[Факультет компьютерных систем и сетей]
  #place(top + left, dy: 137.5pt)[Кафедра информатики]
  #place(top + left, dy: 169.7pt)[Дисциплина: Архитектура вычислительных систем]

  #place(top + center, dy: 274.3pt, align(center)[
    ПОЯСНИТЕЛЬНАЯ ЗАПИСКА \
    курсового проекта \
    на тему
  ])
  #place(top + center, dy: 338.7pt, align(center)[
    *АВТОМОБИЛЬНЫЙ ПАРКТРОНИК НА БАЗЕ ESP32*
  ])
  #place(top + center, dy: 370.9pt)[БГУИР КП 6-05-0612-02 007 ПЗ]

  #place(top + left, dy: 467.5pt, grid(
    columns: (354pt, 1fr),
    rows: (24.15pt, 24.15pt, auto),
    [Студент], [Е. С. Буткевич],
    [Руководитель], [А. Н. Марков],
    [Нормоконтролёр], [А. А. Калиновская],
  ))

  #place(top + center, dy: 717.1pt)[Минск 2026]
]
