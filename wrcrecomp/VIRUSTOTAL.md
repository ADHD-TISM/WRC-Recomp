# VirusTotal check before a RecompLauncher submission

Run this check on every Windows release zip before you submit it or tag it Latest.
Goal: 0 detections, or only known false positives that are already reported.

The checker lives in `C:\Users\Destroyer\Desktop\rea\vtcheck\vtcheck.py`.
It needs Python 3 only. It reads the API key from `VT_API_KEY`.

## 1. One-time setup

1. Sign in at https://www.virustotal.com and open your profile > API key.
2. Set the key for your user account:

   ```powershell
   [Environment]::SetEnvironmentVariable("VT_API_KEY", "<your key>", "User")
   ```

3. Open a new terminal so the variable loads.

> **Warning:** Never commit the key or paste it into a repo file.
> The free key allows 4 requests per minute and 500 per day. The checker paces itself.

## 2. Check the release zip

> **Warning:** `--upload` shares the file with VirusTotal and its partner vendors.
> Only upload builds you are ready to publish.

1. Build the release zip.
2. Run the check on the zip and on each program inside it:

   ```powershell
   python -I "C:\Users\Destroyer\Desktop\rea\vtcheck\vtcheck.py" --inner --upload "<path to release zip>"
   ```

3. Read the result line for each file:
   - `PASS` — detections are within the limit (default 0).
   - `FAIL` — at least 1 engine flagged it. The engine, its verdict and its false-positive contact are listed.
   - `NOT ON VIRUSTOTAL` — rerun with `--upload`.
   - `NOT SCANNED YET` — VirusTotal unpacked it from the zip but has not scanned it. Rerun in 5 minutes.
4. `--inner` skips the Microsoft runtime DLLs that PyInstaller bundles. Add `--inner-all` to check them too.
5. The checker saves `<zip>.vt.json` next to the zip. Keep it for the next release.

Exit codes: `0` pass, `1` too many detections, `2` no verdict: an error, a file not on VirusTotal or not scanned yet, or no API key.

## 3. Compare with the last release

1. Run with the previous report:

   ```powershell
   python -I "C:\Users\Destroyer\Desktop\rea\vtcheck\vtcheck.py" --inner --compare "<old zip>.vt.json" "<new zip>"
   ```

2. Check the `NEW` lines. A new engine means the build change raised a flag.
3. If a result looks stale, add `--rescan` to ask VirusTotal for a fresh scan.

> **Note:** A rescan with the free key can stay queued over 20 minutes. Add `--wait 60`, or rerun without `--rescan` later.

## Results on 2026-11-30

| Build | Zip | Main program | Engines |
|---|---|---|---|
| Dave Mirra BMX v1.2.6 | 1/66 | 1/68 | Bkav |
| Dave Mirra BMX 2 v0.2.5 | 1/67 | 3/68 | Bkav, Panda, Skyhigh |
| Mat Hoffman 2 launcher (test, one-folder, source bootloader) | 1/65 | 2/68 | Bkav, Skyhigh |
| South Park 64 (test) | 1/67 | 1/68 | Rising |
| WRC wrc.exe (test, debug info stripped) | 0/67 | 0/68 | none |

## 4. If an engine flags the build

Try the build fixes first. Report to the vendor only if the flag stays.

1. Build fixes that lowered detections on the Dave Mirra projects:
   - Build the PyInstaller bootloader from source, not the stock one (4/74 -> 1/66).
   - Use PyInstaller one-folder mode, not one-file (exe 4/68 -> 2/68).
   - Ship helper programs (such as `chdread.exe`) beside the exe, not packed inside it.
   - Do not pack the game exe with UPX or any other packer.
2. Rebuild, then rerun step 2.
3. If the flag stays, report a false positive to that vendor:
   - Use the contact the checker prints.
   - Include the VirusTotal link and the GitHub release link.
   - Full contact list: https://docs.virustotal.com/docs/false-positive-contacts
4. Once reported, mark the engine as known so the check passes:

   ```powershell
   python -I "C:\Users\Destroyer\Desktop\rea\vtcheck\vtcheck.py" --inner --ignore "Bkav" "<path to release zip>"
   ```

## 5. Without an API key

1. Run the checker with no key set. It prints each file's SHA-256 and VirusTotal link.
2. Open the link. If VirusTotal has no report, upload by hand at https://www.virustotal.com/gui/home/upload.
3. Add `--open` to open the pages in your browser.

## Options

| Option | Effect |
|---|---|
| `--inner` | Also check `.exe`, `.dll`, `.pyd` and scripts inside the zip |
| `--inner-all` | With `--inner`, also check bundled Microsoft runtime DLLs |
| `--upload` | Upload files VirusTotal has not seen |
| `--rescan` | Ask for a fresh scan of known files |
| `--wait N` | Minutes to wait in all for each zip and the files inside it (default 20); then the report VirusTotal has is used |
| `--max N` | Detections allowed per file (default 0) |
| `--ignore A,B` | Engines treated as known false positives |
| `--compare F` | Compare with an earlier `.vt.json` report |
| `--key-file F` | Read the key from a file instead of `VT_API_KEY` |
| `--open` | Open each VirusTotal page in the browser |
| `--no-save` | Do not write `<zip>.vt.json` |
