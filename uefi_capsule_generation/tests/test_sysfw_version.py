# --------------------------------------------------------------------
# Copyright (c) 2026 Dezhen Lu
# SPDX-License-Identifier: BSD-3-Clause-Clear
# --------------------------------------------------------------------

"""Tests for the paths SYSFW_VERSION_program reads and writes."""

import pytest

from qcom_capsule_tool.SYSFW_VERSION_program import The_Main


def generate(path, fw_version, lowest):
    The_Main(["-Gen", "-FwVer", fw_version, "-LFwVer", lowest, "-O", str(path)])


@pytest.mark.parametrize("absolute", [False, True], ids=["relative", "absolute"])
def test_version_file_in_another_directory(tmp_path, monkeypatch, capsys, absolute):
    monkeypatch.chdir(tmp_path)
    (tmp_path / "build").mkdir()
    path = tmp_path / "build" / "SYSFW_VERSION.bin"
    if not absolute:
        path = path.relative_to(tmp_path)
    # Version files left by an earlier run: the one in the working directory
    # must not be picked up, and the requested one must be rewritten rather
    # than only deleted.
    generate("SYSFW_VERSION.bin", "0.0.1.1", "0.0.1.1")
    (tmp_path / "build" / "SYSFW_VERSION.bin").write_bytes(b"old")

    generate(path, "0.0.1.2", "0.0.1.0")
    assert (tmp_path / "build" / "SYSFW_VERSION.bin").is_file()
    assert not (tmp_path / "true").exists()

    capsys.readouterr()
    The_Main(["-GetFwVersionHex", str(path)])
    assert capsys.readouterr().out.strip() == "0x10002"
    The_Main(["-GetLSFwVersionHex", str(path)])
    assert capsys.readouterr().out.strip() == "0x10000"
    The_Main(["-PrintAll", str(path)])
    out = capsys.readouterr().out
    assert "FwVerBinaryData.FwVersion: 65538" in out
    assert "FwVerBinaryData.LowestSupported: 65536" in out
