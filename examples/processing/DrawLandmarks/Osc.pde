// Receives OSC on its own thread and keeps the latest values for each address.

import java.net.*;
import java.nio.ByteBuffer;
import java.util.concurrent.ConcurrentHashMap;

class Osc extends Thread {
  final int TOO_OLD = 300;  // milliseconds

  final ConcurrentHashMap<String, Object[]> latest = new ConcurrentHashMap<String, Object[]>();
  final ConcurrentHashMap<String, Integer> times = new ConcurrentHashMap<String, Integer>();
  final int port;
  DatagramSocket socket;
  volatile int lastTime = -TOO_OLD;

  Osc(int port) {
    this.port = port;

    try {
      socket = new DatagramSocket(port);
      setDaemon(true);
      start();
      println("Listening on port " + port);
    } catch (SocketException e) {
      println(status());
    }
  }

  // The latest values for an address, or null if none came lately. Nothing is sent for a hand,
  // body or face that isn't visible.
  Object[] get(String address) {
    Integer time = times.get(address);
    return time != null && millis() - time < TOO_OLD ? latest.get(address) : null;
  }

  String status() {
    if (socket == null) {
      return "Port " + port + " is taken. Close the other program that uses it, then run this again.";
    }

    if (millis() - lastTime < 1000) {
      return "Receiving on port " + port;
    }

    return "Nothing is arriving on port " + port + ". Is WebcamPoseToOsc running, with something to track?";
  }

  void run() {
    byte[] data = new byte[65535];

    while (true) {
      try {
        DatagramPacket packet = new DatagramPacket(data, data.length);
        socket.receive(packet);
        read(ByteBuffer.wrap(data, 0, packet.getLength()));
      } catch (Exception e) {
        println("Ignored a message: " + e);
      }
    }
  }

  void read(ByteBuffer message) {
    String address = readString(message);
    String types = readString(message);
    Object[] values = new Object[types.length() - 1];  // types starts with a comma

    for (int i = 0; i < values.length; i++) {
      char type = types.charAt(i + 1);
      values[i] = type == 'f' ? (Object) message.getFloat() : type == 'i' ? (Object) message.getInt() : readString(message);
    }

    latest.put(address, values);
    times.put(address, millis());
    lastTime = millis();
  }

  // Ends with a zero, then is padded to a multiple of four bytes
  String readString(ByteBuffer message) {
    StringBuilder text = new StringBuilder();

    for (byte b = message.get(); b != 0; b = message.get()) {
      text.append((char) b);
    }

    message.position((message.position() + 3) / 4 * 4);
    return text.toString();
  }
}
