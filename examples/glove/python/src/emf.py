from __future__ import annotations

import argparse

import qnbot_sdk.glove as glove_module
from qnbot_sdk import Sample, Sdk, SerialConnection, Side, SubscriptionConfig
from qnbot_sdk.glove import GloveConfig, GloveEmf

EMF_RATE_ATTRS = {
    "25": "HZ_25",
    "50": "HZ_50",
    "100": "HZ_100",
}


def resolve_emf_rate(rate: str | None) -> object | None:
    if rate is None:
        return None
    emf_rate_type = getattr(glove_module, "GloveEmfRate", None)
    if emf_rate_type is None:
        raise RuntimeError(
            "--rate requires a newer qnbot-sdk-glove package with GloveEmfRate support"
        )
    return getattr(emf_rate_type, EMF_RATE_ATTRS[rate])


def select_emf_channel(device: object, rate: str | None) -> object:
    emf_rate = resolve_emf_rate(rate)
    if hasattr(device, "enable_emf"):
        emf_rate_type = getattr(glove_module, "GloveEmfRate", None)
        if emf_rate_type is None:
            raise RuntimeError(
                "qnbot-sdk-glove exposes enable_emf without GloveEmfRate"
            )
        selected_rate = (
            emf_rate if emf_rate is not None else getattr(emf_rate_type, "HZ_100")
        )
        device.enable_emf(selected_rate)  # type: ignore[attr-defined]
    return device.emf()  # type: ignore[attr-defined]


def print_emf(sample: Sample[GloveEmf]) -> None:
    payload = sample.value.payload
    if payload.emf_time is not None:
        print(
            f"emf ref_ms={payload.emf_time.ref} error_ms={payload.emf_time.error} b_error_ms={payload.emf_time.b_error}"
        )
    for channel in payload.channels:
        print(
            f"emf session={payload.session} frame_sequence={payload.frame_sequence} sync={payload.sync} channel={channel.channel_id} units={payload.units} li={channel.li} lq={channel.lq} hi={channel.hi} hq={channel.hq} invalid_mask={channel.invalid_mask}"
        )


def main() -> None:
    arguments = argparse.ArgumentParser(description="Read raw glove EMF observations")
    arguments.add_argument(
        "--port", required=True, help="Serial port for the Helix glove"
    )
    arguments.add_argument(
        "--side",
        choices=(Side.LEFT.value, Side.RIGHT.value),
        required=True,
        help="Physical glove side",
    )
    arguments.add_argument(
        "--rate",
        choices=("25", "50", "100"),
        default=None,
        help="Paired EMF + pose acquisition rate in Hz (default: 100)",
    )
    options = arguments.parse_args()
    resolve_emf_rate(options.rate)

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
        channel = select_emf_channel(device, options.rate)
        channel.with_config(SubscriptionConfig.fifo(512)).subscribe(print_emf)
        glove.start()
        print("running; press Ctrl+C to stop")
        glove.run_forever()
    finally:
        glove.close()


if __name__ == "__main__":
    main()
