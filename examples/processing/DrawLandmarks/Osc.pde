// Receives OSC on its own thread and keeps the latest values for each address.

import java.net.*;
import java.nio.ByteBuffer;
import java.util.concurrent.ConcurrentHashMap;

class Osc extends Thread {
  final ConcurrentHashMap<String, Object[]> latest = new ConcurrentHashMap<String, Object[]>();
  DatagramSocket socket;

  Osc(int port) {
    try {
      socket = new DatagramSocket(port);
      setDaemon(true);
      start();
      println("Listening on port " + port);
    } catch (SocketException e) {
      println("Could not open port " + port + ". Is another program using it?");
    }
  }

  // The values that last came with an address, or null if there were none yet
  Object[] get(String address) {
    return latest.get(address);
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
