#import "bsuir_typst-master/lib/stp2024.typ": list_of_documents

#set page(header: none, footer: none)
#set par(first-line-indent: 0pt, justify: false)
#show rotate: set text(top-edge: "cap-height", bottom-edge: "baseline")

// Короткие подписи в боковых графах должны помещаться на одной строке.
#show "Инв. № дубл.": [Инв. № дубл.]
#show "Взам. Инв. №": [Взам. Инв. №]

// Подпись формата располагается под нижней линией рамки.
#show "Формат А4": it => move(dy: 6pt, it)

#let designation = "БГУИР КП 6-05-0612-02 007 ПЗ"
#let sheet-number = context counter(page).display("1")

#list_of_documents(
  main-table-config: (
    documents: (
      (section-title: "Текстовые документы"),
      (
        code: designation.replace(" ", "\u{202f}"),
        name-lines: ("Пояснительная записка",),
        note: [#sheet-number с.],
      ),
      (code: "", name-lines: ("",), note: ""),
      (section-title: "Графические документы"),
      (
        code: "ГУИР.453501.007.01",
        name-lines: ("Функциональная схема", "алгоритма, реализующего", "программное средство"),
        note: "Формат\u{00a0}А4",
      ),
      (
        code: "ГУИР.453501.007.02",
        name-lines: ("Блок-схема алгоритма,", "реализующего программное", "средство"),
        note: "Формат А3",
      ),
      (
        code: "ГУИР.453501.007.03 ПЛ",
        name-lines: ("Диаграмма показаний", "устройства"),
        note: "Формат\u{00a0}А4",
      ),
      (
        code: "ГУИР.453501.007.04 ПЛ",
        name-lines: ("Диаграмма развёртывания",),
        note: "Формат А3",
      ),
    ),
  ),
  left-table-config: (left-doc-number: "ГУИР.453501.007 ПЗ"),
  footer-table-config: (
    doc-number: designation,
    title: ("Автомобильный парктроник", "на базе ESP32"),
    doc-type: "Ведомость курсового проекта",
    developer: "Буткевич",
    reviewer: "Марков",
    norm-control: "Калиновская",
    approver: "Марков",
    lit: "Т",
    current-page: sheet-number,
    total-pages: sheet-number,
    department: "Кафедра информатики",
    group: "453501",
  ),
)
