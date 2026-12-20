# Hemicycle Generator

[Français](README.md) · **English** · [Sample spreadsheet data](Examples/groups.csv) · [Version checks](VERSIONS.md)

This Unreal Engine 5 C++ plugin generates one Blueprint-accessible static mesh component per seat. The preset has **395 seats across 10 rows** and six groups. Dimensions, angles and counts are editable.

## Installation

1. Select the matching branch from `ue/5.1` through `ue/5.9`. Check the [test matrix](VERSIONS.md). The `original-4.0` tag preserves the original sources.
2. Close Unreal. Place the plugin in your project's `Plugins/HemicycleGenerator` directory. The descriptor `HemicycleGenerator.uplugin` must sit directly inside that directory.
3. Build the **Development Editor** target using your engine's C++ toolchain. Enable **Hemicycle Generator** in Plugins and restart if prompted. Custom distributions such as Pixotope require a build against their own engine.
4. Create a child Blueprint of **Hemicycle Generator Actor** and place it in the level. Set **Seat Mesh** in Details. For a first check, use the engine cube with each group's scale set to 0.15 on all axes. Seats stay invisible until a mesh is assigned in Details or Blueprint.

## Choose the filling direction

Groups receive consecutive indices in **Groups** array order. **Distribution** controls traversal. In both row modes, **Reverse Seats** reverses the order within each row.

| Distribution | Traversal |
|---|---|
| Inner To Outer | First entry of Rows through the last. Bottom to top with the preset. |
| Outer To Inner | Last entry of Rows through the first. |
| Angular Legacy | Original angular sort using Radial Row Bias. Default for existing scenes. Reverse Seats reverses the global sort. |

For left-to-right, bottom-to-top numbering, select **Inner To Outer** and leave **Reverse Seats** unchecked. Check the starting side from your camera. The actor traverses from **Start Angle** to **End Angle** in local space. Toggle **Reverse Seats** if viewed from the opposite side. With the preset, zero-based indices run from 0 to 25 in the first row, 26 to 54 in the second and 342 to 394 in the last. Physical Row Index and Seat Index In Row do not depend on traversal order.

## Refresh from Excel or LibreOffice

1. Open [groups.csv](Examples/groups.csv) in a spreadsheet. Keep the two columns **Group** and **Seats**. Each record describes one group. The first group takes the first seats.
2. Save as **UTF-8 CSV** using commas or semicolons. Use a plain `Group,Seats` or `Group;Seats` header. Names must be unique ignoring case, 1 to 128 characters long and different from `None`. Use nonnegative whole numbers. The sum must equal **Get Row Seat Total**.
3. Set **Groups File** under **Hemicycle → Data**, click **Reload Groups File** and check **Import Status**. Relative paths start at the project directory. For packaged builds, deploy the CSV as a readable external file.
4. Export and reload after each change. For live production controls or another data source, call **Apply Groups CSV** in Blueprint with a complete text snapshot and check the returned boolean. There is no automatic file watcher or native XLSX reader.

Rejected imports preserve the previous layout. Matching group names retain scale and rotation. New groups take default settings. Check totals manually after editing groups directly in Details, which bypasses CSV validation.

### Convert an XLSX workbook to a local control file

The optional converter runs locally on Python 3.10+ without starting Excel. Use a dedicated worksheet with names in column A and integer counts in column B. Set A1 to **Group** and B1 to **Seats**. Recalculate and save the workbook in Excel first. Only cached formula results are read. From the repository root on Windows, run the first three commands once and the last command for each update.

```powershell
python -m venv .venv
.\.venv\Scripts\python.exe -m pip install -r Tools/requirements.txt
.\.venv\Scripts\python.exe Tests/check_excel.py
.\.venv\Scripts\python.exe Tools/excel_to_csv.py "C:/Data/results.xlsx" "C:/Data/live.csv" --sheet "Results" --total 395
```

Omit **--sheet** to use the first worksheet. Set **--total** to the actual capacity. Use a dedicated output CSV, which is replaced after validation. Set **Groups File** to that file and call **Reload Groups File**. Keep production data outside the repository.

## Blueprint controls

- **Generate Hemicycle** rebuilds the components. Call it after changing parameters when automatic construction is disabled. A valid import already triggers generation.
- **On Seat Generated** receives the component, indices and group after the default mesh is assigned. Override the mesh or apply a group material here.
- **Generated Seat Meshes** exposes components and **Generated Seats** exposes metadata. Refresh references after every regeneration.
- **Clear Hemicycle** removes generated components. **Reset Rows To Aligned 395** restores ten aligned rows and regenerates the seats. It leaves groups unchanged.

See the [automated smoke test](Tests/check_editor.py) and [test requirements](VERSIONS.md) before using the plugin in production.
