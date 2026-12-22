package com.qnbot.examples;

import android.content.Context;
import com.qnbot.sdk.Sdk;
import com.qnbot.sdk.SdkConfig;
import com.qnbot.sdk.android.SerialTransport;
import com.qnbot.sdk.config.SerialConnection;
import com.qnbot.sdk.config.Side;
import com.qnbot.sdk.glove.Glove;
import com.qnbot.sdk.glove.GloveConfig;
import com.qnbot.sdk.glove.GloveDevice;
import com.qnbot.sdk.glove.GloveHandPose;
import com.qnbot.sdk.glove.GlovePosePayload;
import com.qnbot.sdk.glove.GloveWristPose;

/** Streams reported glove pose samples before SDK processing from {@code device.emf()}. */
public final class Emf {
  private Emf() {}

  public static void run(Context context, SerialTransport transport, String port, Side side) {
    SdkConfig config = SdkConfig.builder()
                           .device(GloveConfig.builder()
                                       .name("primary")
                                       .side(side)
                                       .connection(SerialConnection.port(port))
                                       .build())
                           .build();
    try (Sdk sdk = new Sdk(config, context, transport); Glove glove = sdk.glove()) {
      GloveDevice device = glove.device();
      device.emf().subscribe(sample -> {
        GlovePosePayload payload = sample.value.payload;
        GloveHandPose hand = payload.hand;
        if (hand == null) {
          System.out.println("EMF hand absent");
        } else {
          String timing = hand.emfTime == null
              ? ""
              : " ref_ms=" + hand.emfTime.ref + " error_ms=" + hand.emfTime.error
                  + " b_error_ms=" + hand.emfTime.bError;
          System.out.println("EMF hand state=" + (hand.fresh ? "fresh" : "held")
              + " timestamp_ms=" + hand.timestampMs + " received_ms=" + hand.receivedMonotonicMs
              + " fingertips=" + hand.fingertips.size() + timing);
        }
        GloveWristPose wrist = payload.wrist;
        if (wrist == null) {
          System.out.println("EMF wrist absent");
        } else {
          String timing = wrist.emfTime == null
              ? ""
              : " ref_ms=" + wrist.emfTime.ref + " error_ms=" + wrist.emfTime.error
                  + " b_error_ms=" + wrist.emfTime.bError;
          System.out.println("EMF wrist state=" + (wrist.fresh ? "fresh" : "held")
              + " valid=" + wrist.valid + " timestamp_ms=" + wrist.timestampMs
              + " received_ms=" + wrist.receivedMonotonicMs
              + " position_m=" + (wrist.pose == null ? null : wrist.pose.position)
              + " quaternion_xyzw=" + (wrist.pose == null ? null : wrist.pose.quaternionXyzw)
              + timing);
        }
      });
      glove.start();
      glove.runForever();
    }
  }
}
