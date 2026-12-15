from __future__ import annotations

import argparse

from qnbot_sdk import Sample, Sdk, SerialConnection, Side, SubscriptionConfig
from qnbot_sdk.glove import GloveConfig, GlovePose


def print_emf(sample: Sample[GlovePose]) -> None:
    payload = sample.value.payload
    hand = payload.hand
    if hand is None:
        print("emf hand absent")
    else:
        timing = ""
        if hand.emf_time is not None:
            timing = (
                f" ref_ms={hand.emf_time.ref} error_ms={hand.emf_time.error}"
                f" b_error_ms={hand.emf_time.b_error}"
            )
        print(
            f"emf hand state={'fresh' if hand.fresh else 'held'} "
            f"timestamp_ms={hand.timestamp_ms} received_ms={hand.received_monotonic_ms} "
            f"fingertips={len(hand.fingertips)}{timing}"
        )
    wrist = payload.wrist
    if wrist is None:
        print("emf wrist absent")
    else:
        pose = wrist.pose
        timing = ""
        if wrist.emf_time is not None:
            timing = (
                f" ref_ms={wrist.emf_time.ref} error_ms={wrist.emf_time.error}"
                f" b_error_ms={wrist.emf_time.b_error}"
            )
        print(
            f"emf wrist state={'fresh' if wrist.fresh else 'held'} valid={wrist.valid} "
            f"timestamp_ms={wrist.timestamp_ms} received_ms={wrist.received_monotonic_ms} "
            f"position_m={pose.position if pose else None} "
            f"quaternion_xyzw={pose.quaternion_xyzw if pose else None}{timing}"
        )


def main() -> None:
    arguments = argparse.ArgumentParser(
        description="Read unfused Helix magnetic positioning pose (EMF)"
    )
    arguments.add_argument(
        "--port", required=True, help="Serial port for the Helix glove"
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
        device.emf().with_config(SubscriptionConfig.fifo(512)).subscribe(print_emf)
        glove.start()
        print("running; press Ctrl+C to stop")
        glove.run_forever()
    finally:
        glove.close()


if __name__ == "__main__":
    main()
