"""Run with the optional Excel dependencies installed."""
import csv
import sys
import tempfile
from pathlib import Path
from openpyxl import Workbook

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "Tools"))
from excel_to_csv import export

with tempfile.TemporaryDirectory() as directory:
    src = Path(directory) / "input.xlsx"
    dst = Path(directory) / "groups.csv"
    book = Workbook()
    ws = book.create_sheet("Sièges")
    ws.append(["Group", "Seats"])
    ws.append(["Équipe, A", 102])
    ws.append(["B", 293])
    book.save(src)
    export(src, dst, "Sièges")
    original = dst.read_bytes()
    with dst.open(encoding="utf-8-sig", newline="") as stream:
        assert list(csv.reader(stream)) == [["Group", "Seats"], ["Équipe, A", "102"], ["B", "293"]]
    for label, count in [("B", 292), ("B", -1), ("B", 293.5), ("équipe, a", 293), ("B", None)]:
        ws["A3"], ws["B3"] = label, count
        book.save(src)
        try:
            export(src, dst, "Sièges")
        except ValueError:
            assert dst.read_bytes() == original
        else:
            raise AssertionError((label, count))
    book.close()
print("EXCEL_CHECK_OK")
