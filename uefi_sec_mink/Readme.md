# UEFI Secure Variable Synchronization (Mink)

## Use case

`uefi_sec_mink` periodically asks the UEFI security Trusted Application (TA) to synchronize eligible changed UEFI variable tables to non-volatile storage. The application makes the TA call through the MinkCom object interface and the `IUEFISecApp` IDL interface. It opens the application using UID `0x19D` and invokes `syncVarTables` with table ID `0`, which requests synchronization of all eligible changed tables.

The executable supports two modes:

- `uefi_sec_mink` starts the long-running service and repeats synchronization every 600 seconds.
- `uefi_sec_mink --once` performs one synchronization attempt and exits.

The systemd unit is `uefi_sec_mink.service`; it starts `/usr/bin/uefi_sec_mink` in the foreground and asks systemd to restart it after a failure. It is ordered after and requires `qteesupplicant.service`.

## Choosing between `uefi_sec` and `uefi_sec_mink`

This repository contains two implementations of the same high-level task, but they use different client interfaces to reach the UEFI security TA:

| Utility | TA communication path | Use it when |
| --- | --- | --- |
| `uefi_sec` | Legacy QSEECom API. The client loads/communicates with the TA using QSEECom commands and the platform's QSEECom/DMA-buffer support. | The target image provides and is configured for the legacy QSEECom-based UEFI security TA interface. |
| `uefi_sec_mink` | MinkCom object API. The client obtains the Mink client environment, opens TA UID `0x19D`, and calls the IDL-defined `syncVarTables` method. | The target image provides the MinkCom service, `minkadaptor`, and the matching Mink IDL interface for the UEFI security TA. |

Choose the implementation that matches the TA and IPC interface enabled in the target software image. These are alternative clients, not interchangeable transports: installing `uefi_sec_mink` does not convert a QSEECom-only TA to Mink, and installing `uefi_sec` does not provide the Mink interface. Avoid enabling both services on one image unless the platform design explicitly requires both, since both request synchronization of the same UEFI variable tables.

## Build requirements

Building this package requires:

- The `minkadaptor` development package and its `pkg-config` metadata.
- The native Mink IDL compiler, `idlc`.
- The IDL sources in `idl/`: `IClientEnv.idl`, `IIO.idl`, `ICredentials.idl`, and `IUEFISecApp.idl`.
- The platform's normal C compiler and Autotools build environment.

`Makefile.am` generates the Mink interface headers from these IDL files during the build. The systemd unit is installed when systemd unit-directory support is detected or configured.

## Runtime notes

The service logs through syslog under the `uefi_sec_mink` identifier. Mink initialization failures cause the process to exit unsuccessfully, after which systemd retries startup after five seconds. In daemon mode, a synchronization failure is logged and the process continues, trying again on the next 600-second interval; with `--once`, a synchronization failure produces a non-zero exit status. Check the process exit status and system log when running one-shot mode.
