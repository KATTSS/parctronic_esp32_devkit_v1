#!/bin/sh
set -eu

report_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
exec typst compile --root "$report_dir" \
    --font-path "$report_dir/fonts" \
    --font-path "$report_dir/bsuir_typst-master/fonts" \
    "$report_dir/main.typ" "${1:-$report_dir/report.pdf}"
