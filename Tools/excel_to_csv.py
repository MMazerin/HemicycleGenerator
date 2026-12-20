"""Export an XLSX worksheet locally, without running macros or evaluating formulas."""
import argparse
import csv
import tempfile
from pathlib import Path

from openpyxl import load_workbook


def export(source, output, sheet=None, total=395):
    if source.suffix.lower() != ".xlsx" or output.suffix.lower() != ".csv":
        raise ValueError("Expected .xlsx input and .csv output")
    if total < 1:
        raise ValueError("Invalid capacity")
    book = load_workbook(source, read_only=True, data_only=True, keep_links=False)
    try:
        page = book[sheet] if sheet else book.worksheets[0]
        cells = page.iter_rows(max_col=2, values_only=True)
        if next(cells, None) != ("Group", "Seats"):
            raise ValueError("A1=Group, B1=Seats")
        rows, names = [], set()
        for line, (label, count) in enumerate(cells, start=2):
            if label is None and count is None:
                continue
            name = label.strip() if isinstance(label, str) else ""
            if (not name or len(name) > 128 or name.casefold() in names
                    or name.casefold() == "none" or name[0] in "=+-@"
                    or any(ord(c) < 32 for c in name)):
                raise ValueError(f"A{line}: invalid or duplicate group")
            if type(count) is not int or count < 0:
                raise ValueError(f"B{line}: expected a non-negative integer")
            names.add(name.casefold())
            rows.append((name, count))
        if sum(count for _, count in rows) != total:
            raise ValueError(f"Expected {total} seats")
    finally:
        book.close()
    with tempfile.NamedTemporaryFile(mode="w", encoding="utf-8-sig", newline="",
                                     dir=output.parent, delete=False) as handle:
        temp = Path(handle.name)
        writer = csv.writer(handle)
        writer.writerow(("Group", "Seats"))
        writer.writerows(rows)
    try:
        temp.replace(output)
    finally:
        temp.unlink(missing_ok=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--sheet")
    parser.add_argument("--total", type=int, default=395)
    args = parser.parse_args()
    try:
        export(**vars(args))
    except (ValueError, KeyError, OSError) as exc:
        parser.error(str(exc))
    print(f"OK: {args.total} -> {args.output}")
