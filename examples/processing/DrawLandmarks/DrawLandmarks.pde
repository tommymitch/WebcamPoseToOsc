// Draws the hands, body and face that WebcamPoseToOsc sends. Nearer landmarks are larger. The
// smallest and largest dots are fractions of the size of the hand, body or face.
// Needs no libraries: the Osc tab does the receiving.

final int PORT = 8000;

final int[][] HAND_LINES = {
  {0, 1, 2, 3, 4}, {0, 5, 6, 7, 8}, {9, 10, 11, 12}, {13, 14, 15, 16}, {0, 17, 18, 19, 20}, {5, 9, 13, 17}
};
final int[][] BODY_LINES = {
  {8, 6, 5, 4, 0, 1, 2, 3, 7}, {9, 10}, {11, 12, 24, 23, 11}, {11, 13, 15, 17, 19, 15, 21},
  {12, 14, 16, 18, 20, 16, 22}, {23, 25, 27, 29, 31, 27}, {24, 26, 28, 30, 32, 28}
};
final int[][] NO_LINES = {};

Osc osc;

void setup() {
  size(960, 720);
  osc = new Osc(PORT);
}

void draw() {
  background(24);
  drawLandmarks("/face", color(238, 130, 238), NO_LINES, 0.004, 0.016);
  drawLandmarks("/body", color(50, 205, 50), BODY_LINES, 0.006, 0.014);
  drawLandmarks("/hand/left", color(0, 191, 255), HAND_LINES, 0.035, 0.09);
  drawLandmarks("/hand/right", color(255, 165, 0), HAND_LINES, 0.035, 0.09);

  Object[] smile = osc.get("/face/expressions");

  if (isVisible("/face") && smile != null) {
    fill(255);
    textSize(16);
    text("Smile " + nf((Float) smile[44], 1, 2), 16, 28);
  }
}

boolean isVisible(String thing) {
  Object[] present = osc.get(thing + "/present");
  return present != null && (Integer) present[0] == 1;
}

void drawLandmarks(String thing, int colour, int[][] lines, float smallest, float largest) {
  Object[] values = osc.get(thing + "/landmarks");

  if (values == null || !isVisible(thing)) {
    return;
  }

  // x, y, z of landmark 0, then x, y, z of landmark 1, and so on
  PVector[] points = new PVector[values.length / 3];
  float nearest = Float.MAX_VALUE, farthest = -Float.MAX_VALUE;
  float left = width, right = 0, top = height, bottom = 0;

  for (int i = 0; i < points.length; i++) {
    points[i] = new PVector((Float) values[3 * i] * width, (Float) values[3 * i + 1] * height, (Float) values[3 * i + 2]);
    nearest = min(nearest, points[i].z);
    farthest = max(farthest, points[i].z);
    left = min(left, points[i].x);
    right = max(right, points[i].x);
    top = min(top, points[i].y);
    bottom = max(bottom, points[i].y);
  }

  float size = max(right - left, bottom - top);

  stroke(colour);
  strokeWeight(3);

  for (int[] line : lines) {
    for (int i = 1; i < line.length; i++) {
      line(points[line[i - 1]].x, points[line[i - 1]].y, points[line[i]].x, points[line[i]].y);
    }
  }

  noStroke();

  for (PVector point : points) {
    float nearness = farthest > nearest ? (farthest - point.z) / (farthest - nearest) : 1;
    fill(lines.length > 0 ? color(255) : colour, 90 + 165 * nearness);
    circle(point.x, point.y, size * lerp(smallest, largest, nearness));
  }
}
