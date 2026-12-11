# Capsule Generation Tools

## 1. Introduction to the Capsule Generation Tools

Capsule Generation Tools are specialized utilities designed to create capsule
files, which are essential for performing firmware updates on various devices.
These tools streamline the process of packaging firmware updates into a format
that can be easily deployed and applied to the target hardware.

## 2. Overview of the Capsule Generation Tools

The tools are packaged as a single standard Python distribution
(`qcom-capsule-tool`) runnable on Linux, macOS, and Windows (via MSYS2). By
using OpenSSL for certificate generation and signing, the tools ensure that
firmware updates are secure and authenticated.

[poetry]: https://python-poetry.org/
[pipx]: https://pipx.pypa.io/
[pip]: https://pip.pypa.io/

### 2.1 Installation

**Requirements (all install methods):**

- Python 3.9 or newer.
- A C compiler and [SWIG](https://www.swig.org/) **older than 4.5.0**. The
  `pylibfdt` dependency ships only as a source distribution and its SWIG
  interface still uses a macro that SWIG 4.5.0 removed, so builds against
  SWIG 4.5+ install fine but fail at import time with
  `undefined symbol: PyInt_AsLong`. Check with `swig -version` and install
  an older release (for example `swig4.0` on Debian/Ubuntu) if needed.

**End users -- install the tool with [pipx][pipx] or [pip][pip]. Poetry is
NOT required:**

```sh
cd uefi_capsule_generation
pipx install .
qcom-capsule-tool --help
```

or, with plain `pip` inside a virtual environment:

```sh
cd uefi_capsule_generation
python3 -m venv .venv
source .venv/bin/activate      # Windows (MSYS2/Git Bash): source .venv/Scripts/activate
pip install .
qcom-capsule-tool --help
```

Run `source .venv/bin/activate` again in each new terminal before using the
tool, or `deactivate` to leave the environment.

Both commands build the package in an isolated environment through the
standard `pyproject.toml` build backend (`poetry-core`, fetched
automatically). The `poetry` command-line tool is never invoked, so it does
not need to be installed, and any version your distribution ships is
irrelevant. `pipx` puts `qcom-capsule-tool` on your `PATH` so you can run it
from any directory.

**Developers -- use [poetry][poetry] for an editable, project-local
environment:**

```sh
cd uefi_capsule_generation
poetry install
poetry run qcom-capsule-tool --help
```

`poetry install` creates `.venv/` next to `pyproject.toml` with all runtime
and dev dependencies (ruff, mypy, pytest). Prefix subsequent commands with
`poetry run`, or activate the venv with `poetry env activate`.

This path requires **Poetry 2.3 or newer**: `pyproject.toml` uses dependency
groups (Poetry >= 1.2) and `[tool.poetry.build-constraints]` (Poetry >= 2.3)
to pin the SWIG version used when building `pylibfdt`. Older releases, such
as Poetry 1.1.x from some distribution packages, reject the file with a
configuration validation error on every command. Upgrade with
`pipx install poetry` (or `pipx upgrade poetry`) rather than using the
distribution package, or use the end-user install above.

**Ubuntu -- build and install a `.deb`:**

```sh
cd uefi_capsule_generation
sudo apt-get build-dep .   # installs the Build-Depends listed in debian/control
dpkg-buildpackage -us -uc -b
sudo apt-get install -f ../python3-qcom-capsule-tool_*.deb
```

This produces `python3-qcom-capsule-tool`, which installs the
`qcom-capsule-tool` command to `/usr/bin` along with its `python3-libfdt`
and `python3-pyelftools` dependencies from the Ubuntu archive -- no
`pip`/`poetry` step required on the target machine. Useful for baking the
tool into a build image or installing it as a build dependency in a
kernel/firmware build pipeline.

Subcommands wrap the individual tools:

| Subcommand              | Replaces script             |
| ----------------------- | --------------------------- |
| `create`                | `capsule_creator.py`        |
| `fv-create`             | `FVCreation.py`             |
| `generate-capsule`      | edk2 `GenerateCapsule.py`   |
| `update-fv-xml`         | `UpdateFvXml.py`            |
| `update-json`           | `UpdateJsonParameters.py`   |
| `sysfw-version-create`  | `SYSFW_VERSION_program.py`  |
| `bin-to-hex`            | `BinToHex.py`               |
| `patch-capsule-cert`    | `patch_capsule_cert.py`     |

### 2.2 Quick start with Make

A `Makefile` wraps the most common developer workflows (uses `poetry run`
under the hood):

```sh
make install     # poetry install
make lint        # ruff check + ruff format --check + mypy
make unittest    # pytest unit tests (golden FFS/FV/capsule fixtures)
make test TARGET=qcs6490   # end-to-end capsule generation for a chip
make test-all              # iterate over every supported chip
make clean
```

Supported `TARGET`s: `qcs6490`, `qcs8300`, `qcs9100`, `iqx7181`, `iqx5121`.
The `test` target downloads chip-specific boot binaries from public URLs,
generates a throwaway test cert chain, patches the target's root-cert
carrier (`xbl_config.elf` for qcs6490/qcs8300/qcs9100, `uefi_dtbs.xz` for
iqx7181/iqx5121) with the new root cert, and runs `qcom-capsule-tool`
end-to-end. Output lands in `build/$(TARGET)/capsule_file.cap`.

## 3. Working of the Host Signing Tool

### 3.1 Pre-requisites to Run the Tool

**For Linux:**

1. **OpenSSL**: A toolkit for the Transport Layer Security (TLS) and Secure
   Sockets Layer (SSL) protocols.
1. **Python3**: version 3.9 or newer.
1. **GIT**: version control system.
1. **qcom-capsule-tool**: installed as described in
   [2.1 Installation](#21-installation). Poetry is only needed for
   development.

**For Windows:**

1. **OpenSSL**: Same as above.
1. **Python3**: Same as above.
1. **GIT**: version control system.
1. **qcom-capsule-tool**: Same as above.

Before starting the capsule generation process, you need to generate OpenSSL
certificates as mentioned in
[Capsule-Based System Firmware Update - Generate Keys][capsule-keys].
These certificates should be placed in a separate folder named 'Certificates'.

[capsule-keys]: https://www.tianocore.org/tianocore-wiki.github.io/reference/specs-standards/capsule_based_system_firmware_update_generate_keys.html

Sample Certificates folder:

```
QcFMPCert.pem
QcFMPRoot.pub.pem
QcFMPSub.pub.pem
```

The `QcFMPRoot.cer` (or `NewRoot.cer`) is the DER-encoded root certificate
of that chain. The device only accepts capsules signed with this chain if
the certificate is embedded in the boot firmware as the
`QcCapsuleRootCert` DTB property. The property lives in a device tree
inside a boot config ELF: `uefi_dtbs.elf` on SPI-NOR-boot targets
(IQ-X7181, IQ-X5121, Kaanapali, SM8750, QRB2210-RB1, CQ2390M) and
`xbl_config.elf` on UFS-boot targets (QCS6490, QCS9100, QCS8300, QCS615).

There are two ways to inject it:

- [qdte-lite][qdte-lite] (section 3.2), the lightweight fork of the
  Qualcomm Device Tree Editor that replaces the legacy QDTE tool.
- the `patch-capsule-cert` subcommand (section 3.3), which is built into
  `qcom-capsule-tool` and needs no extra dependency.

Both must run before the config ELF is signed: editing a DTB inside the
ELF invalidates any signature it carried.

[qdte-lite]: https://github.com/qualcomm/qdte-lite

### 3.2 Setting QcCapsuleRootCert with qdte-lite

`qdte-lite` edits device trees and assembles/disassembles the Qualcomm
config-ELF containers that hold them. Install it with `pip` or `uv`
(the headless `--nogui` mode needs no GUI toolkit):

```sh
pip install git+https://github.com/qualcomm/qdte-lite.git
```

`qdte-lite` reads DTB property values as a list of 32-bit hex cells, which
is exactly what `bin-to-hex` writes. Convert the DER certificate once:

```sh
qcom-capsule-tool bin-to-hex QcFMPRoot.cer QcFMPRoot.inc
```

The DTB names inside a container are assigned during disassembly, so
rather than hardcoding them per platform, ask `qdte-lite` where the
property lives and feed the result straight back as the `--modify` target:

```sh
target=$(qdte-lite --nogui --input_file xbl_config.elf \
    --find_property QcCapsuleRootCert)
# e.g. post-ddr-kodiak-1.0.dtb/sw/uefi/uefiplat/QcCapsuleRootCert

mkdir -p out
qdte-lite --nogui \
    --input_file xbl_config.elf \
    --output_path out --output_file xbl_config.elf \
    --modify "${target}=@list:QcFMPRoot.inc"
```

The patched ELF is written to `out/xbl_config.elf` (the output directory
must already exist). `--find_property` exits non-zero when no DTB defines
the property, so a script can bail out instead of producing an image
without the certificate.

`--find_property` may print more than one line. On QLI Hamoa/Purwa, for
example, `uefi_dtbs.elf` carries `QcCapsuleRootCert` both in a base DTB
and in a `.dtbo` overlay, at different node paths. Join the targets with
`&` so a single `--modify` pass patches all of them. `qdte-lite` accepts
the `.xz`-compressed `uefi_dtbs.xz` as input but always writes a plain
ELF, so re-compress the output before flashing:

```sh
targets=$(qdte-lite --nogui --input_file uefi_dtbs.xz \
    --find_property QcCapsuleRootCert)

modify=""
for t in ${targets}; do
    modify="${modify:+${modify}&}${t}=@list:QcFMPRoot.inc"
done

mkdir -p out
qdte-lite --nogui \
    --input_file uefi_dtbs.xz \
    --output_path out --output_file uefi_dtbs.elf \
    --modify "${modify}"

xz -c out/uefi_dtbs.elf > uefi_dtbs.xz
```

This is the flow the meta-qcom Yocto layer uses in
[qcom-oem-cert.bbclass][meta-qcom-oem-cert], where a dedicated
`firmware-qcom-oem-cert` recipe injects the certificate into
`xbl_config.elf` and `uefi_dtbs.xz` after the boot firmware is deployed
and before the capsule is built.

[meta-qcom-oem-cert]: https://github.com/qualcomm-linux/meta-qcom/pull/3043

### 3.3 Setting QcCapsuleRootCert with patch-capsule-cert

As a self-contained alternative that needs no external tool, use the
`patch-capsule-cert` subcommand to patch the certificate directly into
`uefi_dtbs.elf`/`uefi_dtbs.xz` or `xbl_config.elf`. It takes the `.cer`
as-is, with no `bin-to-hex` step. The ELF type is auto-detected at
runtime, and a `.xz` input or output path is transparently
decompressed/recompressed (pure-Python `lzma`, no `xz` binary required)
around the patch step -- the same command and `.cer` file work for all
three cases.

```sh
qcom-capsule-tool patch-capsule-cert <input.elf> <cert.cer> <output.elf>
```

- `<input.elf>`: Input file -- `uefi_dtbs.elf`/`uefi_dtbs.xz` (for targets
  IQ-X7181, IQ-X5121, Kaanapali, SM8750, QRB2210-RB1, CQ2390M) or
  `xbl_config.elf` (for QCS6490, QCS9100, QCS8300, QCS615).
- `<cert.cer>`: DER certificate file (e.g. `QcFMPRoot.cer` or `NewRoot.cer`).
- `<output.elf>`: Path for the patched output file. Give it a `.xz` suffix
  to have the patched ELF recompressed on write.

Optional arguments:

- `--prop-name <name>`: DTB property name to patch (default: `QcCapsuleRootCert`).
- `--meta-ph <index>`: XBLConfig metadata program-header index (default: `1`).

Example for a `uefi_dtbs` target:

```sh
qcom-capsule-tool patch-capsule-cert \
  uefi_dtbs.elf QcFMPRoot.cer uefi_dtbs_patched.elf
```

Example for an xz-compressed `uefi_dtbs` target (IQ-X7181/IQ-X5121):

```sh
qcom-capsule-tool patch-capsule-cert \
  bootbinaries/spinor/uefi_dtbs.xz QcFMPRoot.cer bootbinaries/spinor/uefi_dtbs.xz
```

Example for a `xbl_config` target:

```sh
qcom-capsule-tool patch-capsule-cert \
  xbl_config.elf QcFMPRoot.cer xbl_config_patched.elf
```

## 4. Steps to Generate Capsule Files

Clone the repository and enter the
`cbsp-boot-utilities/uefi_capsule_generation/` directory:

```sh
git clone https://github.com/quic/cbsp-boot-utilities.git
```

1. **Generate Firmware Version bin File:**

   ```sh
   qcom-capsule-tool sysfw-version-create \
     -Gen -FwVer 0.0.A.B -LFwVer 0.0.0.0 -O SYSFW_VERSION.bin
   ```

   Where A and B are the version numbers:

   - `-Gen`: Generate a new firmware version file.
   - `-FwVer`: Specifies the firmware version.
   - `-LFwVer`: Specifies the lowest firmware version.
   - `-O`: Output file name.

   To print the Firmware Versions in the `.bin` file:

   ```sh
   qcom-capsule-tool sysfw-version-create --PrintAll SYSFW_VERSION.bin
   ```

1. **Generate/Update FvUpdate.xml with Firmware entries:**

   This subcommand generates the `FvUpdate.xml` file with firmware
   entries:

   ```sh
   qcom-capsule-tool update-fv-xml -S <StorageType> -T <Target>
   ```

   or using a local partition configuration file:

   ```sh
   qcom-capsule-tool update-fv-xml -F <partition.conf>
   ```

   - `-S <StorageType>`: Storage type, `EMMC`, `UFS`, `NORUFS`, or `NORNVME`.
   - `-T <Target>`: Target platform, `QCS6490`, `QCS9100`, `QCS8300`,
     `QCS615`, `QRB2210` (Agatti, EMMC), `CQ2390M` (Shikra, EMMC),
     `IQ-X7181` (Hamoa, NORUFS/NORNVME), `IQ-X5121` (Purwa, NORUFS/NORNVME),
     `Kaanapali` (UFS), `SM8750` (Pakala, UFS), or `Glymur` (NORNVME).
   - `-F <partition.conf>`: Path to a local `partition.conf` file.
   - `--ptool-path <dir>`: Path to an existing `qcom-ptool` checkout.
     When provided, the repository is not cloned from GitHub.
   - `--update-partitions <name1,name2,...>`: Comma-separated base
     partition names (e.g. `dtb,uefi_dtb` or `XBL_SC,uefi_dtb`) whose
     `FwEntry.Operation` should be set to `UPDATE`; every other entry is
     left at `IGNORE`. Omit the flag to keep the previous behavior (every
     entry `IGNORE` — you then edit the XML by hand, see below).

   Once `FvUpdate.xml` is generated, update the `Operation` field for
   each firmware entry as needed if you didn't use `--update-partitions`.
   By default the operation is set to `IGNORE`.

1. **Create Firmware Volume (FV):**

   - Ensure the `/Images` folder contains all the required firmware images
     for Capsule generation.
   - Update `FvUpdate.xml` with `FwEntry` for each firmware image,
     referencing the corresponding image in the `/Images` folder.
   - Refer to `FirmwarePartitions.md` for Partitions related information.

   ```sh
   qcom-capsule-tool fv-create firmware.fv -FvType SYS_FW \
     FvUpdate.xml SYSFW_VERSION.bin Images/
   ```

   - `firmware.fv`: The firmware volume file.
   - `-FvType`: Type of firmware volume.
   - `FvUpdate.xml`: XML file for firmware update.
   - `SYSFW_VERSION.bin`: The firmware version file generated in the
     previous step.
   - `Images/`: Directory containing the images.
   - `--glymur`: Provide this argument for only glymur target.

   FFS and FV images are generated natively in Python; no edk2
   checkout or BaseTools binaries are required.

1. **Update JSON Parameters:**

   ```sh
   qcom-capsule-tool update-json \
     -j config.json \
     -f SYS_FW \
     -b SYSFW_VERSION.bin \
     -pf firmware.fv \
     -p Certificates/QcFMPCert.pem \
     -x Certificates/QcFMPRoot.pub.pem \
     -oc Certificates/QcFMPSub.pub.pem \
     -g <ESRT GUID>
   ```

   - `-j config.json`: JSON configuration file.
   - `-f SYS_FW`: Firmware type.
   - `-b SYSFW_VERSION.bin`: Firmware version file.
   - `-pf firmware.fv`: Firmware volume file.
   - `-p Certificates/QcFMPCert.pem`: Certificate file.
   - `-x Certificates/QcFMPRoot.pub.pem`: Root public certificate.
   - `-oc Certificates/QcFMPSub.pub.pem`: Subordinate public certificate.
   - `-g <ESRT GUID>`: ESRT GUID.

   ESRT GUIDs:

   - QCS6490 ESRT GUID: `6F25BFD2-A165-468B-980F-AC51A0A45C52`
   - QCS9100 ESRT GUID: `78462415-6133-431C-9FAE-48F2BAFD5C71`
   - QCS8300 ESRT GUID: `8BF4424F-E842-409C-80BE-1418E91EF343`
   - QCS615 ESRT GUID: `9FD379D2-670E-4BB3-86A1-40497E6E17B0`
   - QRB2210-RB1 ESRT GUID: `A2C156D8-ABBF-49B4-9F3D-8C13-4DDE-977B`
   - CQ2390M ESRT GUID: `BD3276F4-219C-452F-9E59-B15D8F242B75`
   - IQ-X7181 ESRT GUID: `0F6D58FC-2258-4D27-9E23-D77219B0897C`
   - IQ-X5121 ESRT GUID: `185A798B-13B2-4595-BD08-E2770A4BB190`
   - Kaanapali ESRT GUID: `2153308F-BE7C-404A-8605-1FF25E8703B9`
   - SM8750 ESRT GUID: `3409BE01-F1F6-40C2-9336-192FD96606F4`
   - Nord ESRT GUID: `48365319-651F-4155-B5B1-991989325A95`
   - Eliza ESRT GUID: `5BEE195F-A3F0-40C1-8C72-5FB714324EB9`
   - Glymur ESRT GUID: `6BA73695-DFDA-44E9-8699-36E1AE77E021`
   - Hawi ESRT GUID: `CFE34ACF-4CED-4216-8512-7C728524A672`
 
   
   


1. **Generate the Capsule File:**

   ```sh
   qcom-capsule-tool generate-capsule \
     -e -j config.json \
     -o <capsule_name>.cap \
     --capflag PersistAcrossReset \
     -v
   ```

   - `-e`: Enable capsule generation.
   - `-j config.json`: JSON configuration file.
   - `-o <capsule_name>.cap`: Output capsule file.
   - `--capflag PersistAcrossReset`: Flag to persist across reset.
   - `-v`: Verbose mode.

   The subcommand is a drop-in replacement for the JSON encode mode of
   edk2 `GenerateCapsule.py` (OpenSSL signing); no edk2 checkout is
   required.

   To dump info from the Capsule headers:

   ```sh
   qcom-capsule-tool generate-capsule --dump-info capsule.cap
   ```

## 5. Alternative: Master Script

Instead of the above 5 steps, use the `create` subcommand to run all
steps at once:

```sh
qcom-capsule-tool create \
  -fwver 0.0.A.B \
  -lfwver 0.0.0.0 \
  -config config.json \
  -p Certificates/QcFMPCert.pem \
  -x Certificates/QcFMPRoot.pub.pem \
  -oc Certificates/QcFMPSub.pub.pem \
  -guid <ESRT GUID> \
  -capsule <capsule_name>.cap \
  -images /Images \
  -S <StorageType> \
  -T <Target> \
  --ptool-path /path/to/qcom-ptool
```

 - `-S <StorageType>`: Storage type, `EMMC`, `UFS`, `NORUFS`, or `NORNVME`.
 - `-T <Target>`: Target platform, `QCS6490`, `QCS9100`, `QCS8300`,
   `QCS615`, `QRB2210`, `CQ2390M`, `IQ-X7181`, `IQ-X5121`, `Kaanapali`,
   `SM8750`, or `Glymur`. Glymur XML support is enabled automatically
   when `-T Glymur` is used.
 - `--ptool-path <dir>`: Optional path to an existing `qcom-ptool`
   checkout. When provided, the repository is not cloned from GitHub.
 - `--patch-cert <QcFMPRoot.cer>`: Optional. Path to the DER certificate to
   patch in. Required when `--patch-image` is given.
 - `--patch-image <path>`: Optional, repeatable. Path to an image to patch
   `QcCapsuleRootCert` into (`uefi_dtbs.elf`, `uefi_dtbs.xz`, or
   `xbl_config.elf` under `-images`) before the firmware volume is
   created. ELF type and `.xz` compression are auto-detected by
   `patch-capsule-cert` -- pass one `--patch-image` per file to patch.
   Patched copies (same basename) are staged in `./patched_images/` and
   searched ahead of `-images`, so the original files under `-images`
   are never modified. Omit if the images are already patched (e.g. via
   a separate `patch-capsule-cert` step).
 - `--update-partitions <name1,name2,...>`: Optional. Forwarded verbatim
   to `update-fv-xml`'s own `--update-partitions` (see step 2 above) when
   `create` generates `FvUpdate.xml` internally. Omit to keep every entry
   `IGNORE` (unchanged default behavior).

### Example: full pipeline for IQ-X7181 (Hamoa)

IQ-X7181/IQ-X5121 ship their root cert inside `uefi_dtbs.xz` (SPINOR
layout) rather than `xbl_config.elf`. `--update-partitions` marks
`uefi_dtb` as `UPDATE` so the cert-patched `uefi_dtbs.xz` is actually
packed into the capsule and exercised, not just a build input. With
`--patch-cert`/`--patch-image`, this is a single `create` invocation:

Generate a throwaway test cert chain first (this mirrors the Makefile's
`$(CERTS)/QcFMPRoot.inc` recipe -- run it once, not Hamoa/Purwa-specific;
this is a throwaway chain, self-signed with a well-known password, do
not use it for production capsules):

```sh
mkdir -p Certificates && cd Certificates
cp ../../.github/opensslroot.cfg .
mkdir -p demoCA/newcerts && : > demoCA/index.txt && echo 01 > demoCA/serial
openssl rand -out randfile 256
pw=testpassword
openssl genrsa -aes256 -passout pass:$pw -out QcFMPRoot.key 2048
openssl req -new -x509 -config opensslroot.cfg \
  -subj '/CN=OEM Root CA/O=FMP/OU=OEM Key/L=San Diego/ST=California/C=US' \
  -days 3650 -passin pass:$pw -key QcFMPRoot.key -out QcFMPRoot.crt
openssl x509 -in QcFMPRoot.crt -out QcFMPRoot.cer -outform DER
openssl x509 -inform DER -in QcFMPRoot.cer -outform PEM -out QcFMPRoot.pub.pem
openssl genrsa -aes256 -passout pass:$pw -out QcFMPSub.key 2048
openssl req -new -config opensslroot.cfg \
  -subj '/CN=OEM Intermediate CA/O=FMP/OU=OEM Key/L=San Diego/ST=California/C=US' \
  -passin pass:$pw -key QcFMPSub.key -out QcFMPSub.csr
openssl ca -config opensslroot.cfg -extensions v3_ca -batch \
  -in QcFMPSub.csr -days 3650 -out QcFMPSub.crt -cert QcFMPRoot.crt \
  -passin pass:$pw -keyfile QcFMPRoot.key
openssl x509 -in QcFMPSub.crt -outform PEM -out QcFMPSub.pub.pem
openssl genrsa -aes256 -passout pass:$pw -out QcFMPCert.key 2048
openssl req -new -config opensslroot.cfg \
  -subj '/CN=OEM User/O=FMP/OU=OEM Key/L=San Diego/ST=California/C=US' \
  -passin pass:$pw -key QcFMPCert.key -out QcFMPCert.csr
openssl ca -config opensslroot.cfg -batch -in QcFMPCert.csr -days 3650 \
  -out QcFMPCert.crt -cert QcFMPSub.crt -passin pass:$pw -keyfile QcFMPSub.key
openssl pkcs12 -export -passout pass:$pw -out QcFMPCert.pfx \
  -passin pass:$pw -inkey QcFMPCert.key -in QcFMPCert.crt
openssl pkcs12 -passin pass:$pw -in QcFMPCert.pfx -nodes -out QcFMPCert.pem
cd ..
```

```sh
qcom-capsule-tool create \
  -fwver 0.0.1.2 \
  -lfwver 0.0.0.0 \
  -config config.json \
  -p Certificates/QcFMPCert.pem \
  -x Certificates/QcFMPRoot.pub.pem \
  -oc Certificates/QcFMPSub.pub.pem \
  -guid 0F6D58FC-2258-4D27-9E23-D77219B0897C \
  -capsule capsule_file.cap \
  -images bootbinaries/spinor \
  -S NORUFS \
  -T IQ-X7181 \
  --patch-cert Certificates/QcFMPRoot.cer \
  --patch-image bootbinaries/spinor/uefi_dtbs.xz \
  --update-partitions uefi_dtb
```

Or the equivalent broken out into the individual 5 steps:

```sh
qcom-capsule-tool update-fv-xml -T IQ-X7181 -S NORUFS \
  --update-partitions uefi_dtb

qcom-capsule-tool patch-capsule-cert \
  bootbinaries/spinor/uefi_dtbs.xz Certificates/QcFMPRoot.cer \
  bootbinaries/spinor/uefi_dtbs.xz

qcom-capsule-tool sysfw-version-create \
  -Gen -FwVer 0.0.1.2 -LFwVer 0.0.0.0 -O SYSFW_VERSION.bin

qcom-capsule-tool fv-create firmware.fv -FvType SYS_FW FvUpdate.xml \
  SYSFW_VERSION.bin ./bootbinaries/spinor

qcom-capsule-tool update-json -j config.json -f SYS_FW \
  -b SYSFW_VERSION.bin -pf firmware.fv \
  -p Certificates/QcFMPCert.pem \
  -x Certificates/QcFMPRoot.pub.pem \
  -oc Certificates/QcFMPSub.pub.pem \
  -g 0F6D58FC-2258-4D27-9E23-D77219B0897C

qcom-capsule-tool generate-capsule -e -j config.json -o capsule_file.cap \
  --capflag PersistAcrossReset -v
```

Or reuse the Makefile end-to-end (same steps, with real boot binaries
downloaded and cached automatically):

```sh
cd uefi_capsule_generation
make test TARGET=iqx7181   # or TARGET=iqx5121
```
