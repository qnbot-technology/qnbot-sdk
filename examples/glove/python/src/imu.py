from __future__ import annotations

import argparse
from threading import Lock

from qnbot_sdk import Sample, Sdk, SerialConnection, Side, SubscriptionConfig
from qnbot_sdk.glove import (
    GloveConfig,
    GloveImu,
    GlovePose,
)


_stdout_lock = Lock()


def print_imu(sample: Sample[GloveImu]) -> None:
    with _stdout_lock:
        for imu in sample.value.payload.imus:
            print(
                f"imu id={imu.id} location={imu.location.value} valid={imu.valid} fresh={imu.fresh} "
                f"angular_velocity_rad_s={imu.values.angular_velocity_rad_s} "
                f"acceleration_mps2={imu.values.acceleration_mps2}"
            )
        mag = sample.value.payload.magnetometer
        if mag is None:
            print("magnetometer absent")
        elif (
            mag.valid and mag.x is not None and mag.y is not None and mag.z is not None
        ):
            print(
                f"magnetometer valid=true units={mag.units} field=[{mag.x}, {mag.y}, {mag.z}]"
            )
        else:
            print(f"magnetometer valid=false units={mag.units}")


def print_pose(sample: Sample[GlovePose]) -> None:
    with _stdout_lock:
        hand = sample.value.payload.hand
        if hand is None:
            print("hand absent")
        else:
            print(
                f"hand state={'fresh' if hand.fresh else 'held'} "
                f"timestamp_ms={hand.timestamp_ms} received_ms={hand.received_monotonic_ms} "
                f"fingertips={len(hand.fingertips)}"
            )
        wrist = sample.value.payload.wrist
        if wrist is None:
            print("wrist absent")
        else:
            pose = wrist.pose
            print(
                f"wrist state={'fresh' if wrist.fresh else 'held'} valid={wrist.valid} "
                f"timestamp_ms={wrist.timestamp_ms} received_ms={wrist.received_monotonic_ms} "
                f"position_m={pose.position if pose else None} "
                f"quaternion_xyzw={pose.quaternion_xyzw if pose else None}"
            )


def main() -> None:
    arguments = argparse.ArgumentParser(
        description="Read glove angular velocity (rad/s) and acceleration (m/s²)"
    )
    arguments.add_argument(
        "--port", required=True, help="Serial port for the glove or wireless Receiver"
    )
    arguments.add_argument(
        "--side",
        choices=(Side.LEFT.value, Side.RIGHT.value),
        required=True,
        help="Physical glove side",
    )
    options = arguments.parse_args()

    sdk = Sdk(
        devices=(
            GloveConfig(
                side=Side(options.side),
                connection=SerialConnection(port=options.port),
            ),
        )
    )
    glove = sdk.glove()
    device = glove.device()

    try:
        device.imu().with_config(SubscriptionConfig.fifo(512)).subscribe(print_imu)
        device.pose().subscribe(print_pose)
        glove.start()
        with _stdout_lock:
            print("running; press Ctrl+C to stop")
        glove.run_forever()
    finally:
        glove.close()


if __name__ == "__main__":
    main()
