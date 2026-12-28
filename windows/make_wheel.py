# SPDX-License-Identifier: Apache-2.0
"""Packs the files that windows/build-python.cmd built into a wheel, so that pip checks the versions the libraries need of each other.

  python windows/make_wheel.py <output folder>      run it with the Python the extension module was built for

The version is upstream's with "+windows1" behind it. A requirement such as tt-umd==0.9.17 accepts it (PEP 440: a local label is
ignored when the requirement has none), and it still tells the port apart from upstream's Linux wheel.
"""
import base64, hashlib, pathlib, re, sys, tomllib, zipfile

ROOT = pathlib.Path(__file__).resolve().parents[1]
SOURCE = "https://github.com/SoakLab/tt-umd"


def write_wheel(out, name, version, pyproject, requires, files, entry_points=""):
    """Writes a wheel (PEP 427): `files` is a list of (path in the wheel, bytes). Metadata comes from pyproject.toml."""
    project = pyproject["project"]
    tag = f"cp{sys.version_info[0]}{sys.version_info[1]}-cp{sys.version_info[0]}{sys.version_info[1]}-win_amd64"
    dist = f"{name.replace('-', '_')}-{version}"
    info = f"{dist}.dist-info"
    meta = ["Metadata-Version: 2.1", f"Name: {name}", f"Version: {version}", f"Summary: {project['description']} (Windows port for the tt-wind driver)"]
    meta += [f"Classifier: {c}" for c in project["classifiers"] if "Linux" not in c]
    meta += ["Classifier: Operating System :: Microsoft :: Windows :: Windows 11"]
    meta += [f"Project-URL: {k}, {v}" for k, v in {"Source": SOURCE, "Upstream": project["urls"]["Source"]}.items()]
    meta += [f"Requires-Python: =={sys.version_info[0]}.{sys.version_info[1]}.*"] + [f"Requires-Dist: {r}" for r in requires]
    readme = (ROOT / "windows/README.md").read_text(encoding="utf-8")
    meta += ["Description-Content-Type: text/markdown", "", readme]
    files = files + [(f"{info}/METADATA", "\n".join(meta).encode()),
                     (f"{info}/WHEEL", f"Wheel-Version: 1.0\nGenerator: make_wheel.py\nRoot-Is-Purelib: false\nTag: {tag}\n".encode())]
    if entry_points:
        files.append((f"{info}/entry_points.txt", entry_points.encode()))
    record = "".join(f"{p},sha256={base64.urlsafe_b64encode(hashlib.sha256(b).digest()).decode().rstrip('=')},{len(b)}\n" for p, b in files)
    files.append((f"{info}/RECORD", (record + f"{info}/RECORD,,\n").encode()))
    out.mkdir(parents=True, exist_ok=True)
    wheel = out / f"{dist}-{tag}.whl"
    with zipfile.ZipFile(wheel, "w", zipfile.ZIP_DEFLATED) as z:
        for path, data in files:
            z.writestr(zipfile.ZipInfo(path, (2026, 1, 1, 0, 0, 0)), data, zipfile.ZIP_DEFLATED)
    print(wheel)


def licences(info, folders):
    """The licence texts of the libraries linked into the extension module."""
    found = []
    for name, (folder, names) in folders.items():
        for n in names:
            found.append((f"{info}/licenses/{name}/{pathlib.Path(n).name}", (pathlib.Path(folder) / n).read_bytes()))
    return found


def source(name, build):
    """The folder CMake took the sources of a linked library from."""
    cache = (ROOT / build / "CMakeCache.txt").read_text(encoding="utf-8")
    return re.search(rf"^CPM_PACKAGE_{name}_SOURCE_DIR:INTERNAL=(.*)$", cache, re.M).group(1)


def main():
    build = ".build/windows-python"
    version = (ROOT / "VERSION").read_text().strip() + "+windows1"
    pyproject = tomllib.loads((ROOT / "pyproject.toml").read_text(encoding="utf-8"))
    built = ROOT / build / "nanobind"
    module = f"tt_umd.cp{sys.version_info[0]}{sys.version_info[1]}-win_amd64.pyd"
    paths = [built / "__init__.py", built / "py.typed", built / module, *sorted((built / "tt_umd").glob("*.py*"))]
    files = [(f"tt_umd/{p.name}", p.read_bytes()) for p in paths if p.is_file()]
    if not (built / "__init__.py").read_bytes():
        sys.exit("The build did not finish. Run windows\\build-python.cmd again and look for the error.")
    info = f"tt_umd-{version}.dist-info"
    files += licences(info, {
        "tt-umd": (ROOT, ["LICENSE", "LICENSE_understanding.txt"]),
        "fmt": (source("fmt", build), ["LICENSE"]),
        "spdlog": (source("spdlog", build), ["LICENSE"]),
        "tt-logger": (source("tt-logger", build), ["LICENSE", "LICENSE_understanding.txt"]),
        "yaml-cpp": (source("yaml-cpp", build), ["LICENSE"]),
        "nanobind": (source("nanobind", build), ["LICENSE"]),
        "robin_map": (source("nanobind", build), ["ext/robin_map/LICENSE"]),
    })
    write_wheel(pathlib.Path(sys.argv[1]), "tt-umd", version, pyproject, [], files)


main()
