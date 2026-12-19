from __future__ import annotations

import argparse
import math
import time

from qnbot_sdk import (
    AlgorithmsConfig,
    CaptureConfig,
    DeviceSelector,
    Sample,
    Sdk,
    SerialConnection,
    Side,
    TargetAlgorithm,
    TargetConfig,
)
from qnbot_sdk.glove import (
    GloveConfig,
    HandJointCommand,
    export_calibration,
    import_calibration,
)


def print_output(sample: Sample[HandJointCommand]) -> None:
    print(
        f"retargeting sequence={sample.sequence} "
        f"target={sample.value.target} joints={sample.value.joints}"
    )


def main() -> None:
    arguments = argparse.ArgumentParser(
        description="Use bone configuration and algorithm parameter overrides"
    )
    arguments.add_argument("--port", required=True)
    arguments.add_argument("--side", choices=("left", "right"), required=True)
    arguments.add_argument("--package-id", required=True)
    arguments.add_argument("--operator-id", default="default")
    arguments.add_argument("--source-name", help="Optional logical device name")
    arguments.add_argument(
        "--use-bone-config", choices=("auto", "true", "false"), default="auto"
    )
    arguments.add_argument("--algorithm-config-path")
    arguments.add_argument(
        "--import-calibration",
        help="Import a .qnbot calibration profile (or legacy .qnbotkey archive) into local persistent storage before starting",
    )
    arguments.add_argument(
        "--export-calibration",
        help="Export persisted operator data for --operator-id into a .qnbot profile after closing",
    )
    arguments.add_argument(
        "--calibration-key",
        help="Calibration .qnbot profile (or legacy .qnbotkey file) for single-session replay",
    )
    arguments.add_argument(
        "--target-name", help="Exact exported target name; omit for unnamed key target"
    )
    arguments.add_argument(
        "--key-output", help="Save the actual consumed key to a new file"
    )
    arguments.add_argument("--seconds", type=float, default=10.0)
    options = arguments.parse_args()
    if not math.isfinite(options.seconds) or options.seconds <= 0:
        arguments.error("--seconds must be finite and greater than 0")
    side = Side(options.side)
    target_name = (
        options.target_name
        if options.calibration_key
        else (options.target_name or "configured_hand")
    )
    usage = {"auto": "auto", "true": True, "false": False}[options.use_bone_config]
    if options.import_calibration:
        imported = import_calibration(
            options.import_calibration, operator_id=options.operator_id
        )
        print(
            f"imported calibration archive: entries={len(imported.entries)} "
            f"operator={imported.operator_id} sha256={imported.key_sha256}",
            flush=True,
        )
    sdk = Sdk(
        devices=(
            GloveConfig(
                name=options.source_name,
                side=side,
                connection=SerialConnection(port=options.port),
            ),
        ),
        algorithms=AlgorithmsConfig(
            capture=CaptureConfig(operator_id=options.operator_id)
        ),
        targets=(
            TargetConfig(
                name=target_name,
                side=side,
                source=DeviceSelector(
                    type="glove", name=options.source_name, side=side
                ),
                algorithms=(
                    TargetAlgorithm(
                        id=options.package_id,
                        use_bone_config=usage,
                        algorithm_config_path=options.algorithm_config_path,
                        calibration_key=options.calibration_key,
                    ),
                ),
            ),
        ),
    )
    glove = sdk.glove()
    device = glove.device()
    try:
        device.output(name=target_name).subscribe(print_output)
        glove.start()
        glove.run_background()
        print(
            f"package={options.package_id} use_bone_config={options.use_bone_config} "
            f"algorithm_config_path={options.algorithm_config_path}",
            flush=True,
        )
        time.sleep(options.seconds)
        if options.key_output:
            saved = device.export_calibration(options.key_output, target_name)
            print(
                f"effective calibration key saved: {saved['path']} sha256={saved['key_sha256']}",
                flush=True,
            )
        glove.request_stop()
        glove.join()
    finally:
        glove.close()
    if options.export_calibration:
        archived = export_calibration(
            options.export_calibration, operator_id=options.operator_id
        )
        print(
            f"offline calibration archive saved: {archived.path} "
            f"entries={len(archived.entries)} sha256={archived.key_sha256}",
            flush=True,
        )
    print("algorithm configuration complete")


if __name__ == "__main__":
    main()
