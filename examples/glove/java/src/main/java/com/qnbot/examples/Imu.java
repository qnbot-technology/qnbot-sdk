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
import com.qnbot.sdk.glove.GloveMagnetometer;

/** Streams unit-typed glove IMU samples. */
public final class Imu {
  private Imu() {}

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
      device.imu().subscribe(sample -> {
        for (com.qnbot.sdk.glove.GloveImuSample imu : sample.value.payload.imus) {
          System.out.println("IMU id=" + imu.id + " location=" + imu.location
              + " valid=" + imu.valid + " fresh=" + imu.fresh);
          System.out.println("angular_velocity_rad_s=" + imu.values.angularVelocityRadS
              + " acceleration_mps2=" + imu.values.accelerationMps2);
        }
        GloveMagnetometer mag = sample.value.payload.magnetometer;
        if (mag == null) {
          System.out.println("magnetometer absent");
        } else if (mag.x != null && mag.y != null && mag.z != null) {
          System.out.println("magnetometer valid=" + mag.valid + " units=" + mag.units + " field=["
              + mag.x + ", " + mag.y + ", " + mag.z + "]");
        } else {
          System.out.println("magnetometer valid=" + mag.valid + " units=" + mag.units + " field=null");
        }
      });
      glove.start();
      glove.runForever();
    }
  }
}
