// Follows the face landmarker of Google's MediaPipe, Apache 2.0
// (https://github.com/google-ai-edge/mediapipe).
#include "FaceTracker.h"

namespace wpo
{

namespace
{
constexpr int landmarkSize = 256;
constexpr float minPresence = 0.5f;
constexpr std::size_t leftOfEyes = 33, rightOfEyes = 263;  // outer corners, as seen in the image

// The landmarks that the expression model looks at.
constexpr std::array<std::size_t, 146> expressionLandmarks {
    0, 1, 4, 5, 6, 7, 8, 10, 13, 14, 17, 21, 33, 37, 39, 40,
    46, 52, 53, 54, 55, 58, 61, 63, 65, 66, 67, 70, 78, 80, 81, 82,
    84, 87, 88, 91, 93, 95, 103, 105, 107, 109, 127, 132, 133, 136, 144, 145,
    146, 148, 149, 150, 152, 153, 154, 155, 157, 158, 159, 160, 161, 162, 163, 168,
    172, 173, 176, 178, 181, 185, 191, 195, 197, 234, 246, 249, 251, 263, 267, 269,
    270, 276, 282, 283, 284, 285, 288, 291, 293, 295, 296, 297, 300, 308, 310, 311,
    312, 314, 317, 318, 321, 323, 324, 332, 334, 336, 338, 356, 361, 362, 365, 373,
    374, 375, 377, 378, 379, 380, 381, 382, 384, 385, 386, 387, 388, 389, 390, 397,
    398, 400, 402, 405, 409, 415, 454, 466, 468, 469, 470, 471, 472, 473, 474, 475,
    476, 477
};

/** The region around a face, turned so that its eyes are level. */
Region regionAround (const Rect& box, Vec2 leftEye, Vec2 rightEye)
{
    return { { box.x + box.width * 0.5f, box.y + box.height * 0.5f },
             std::max (box.width, box.height) * 1.5f,
             std::atan2 (rightEye.y - leftEye.y, rightEye.x - leftEye.x) };
}
}  // namespace

FaceTracker::FaceTracker (const Models& models)
    : detector (models.detector, { .inputSize = 128, .inputLow = -1.0f, .grids = { { 16, 2 }, { 8, 6 } }, .numKeypoints = 6 }),
      landmarkModel (models.landmarks, 2),
      expressionModel (models.expressions, 1)
{
    checkTensorSize (landmarkModel.input (0), landmarkSize * landmarkSize * 3);
    checkTensorSize (landmarkModel.output (0), numFaceLandmarks * 3);
    checkTensorSize (landmarkModel.output (1), 1);
    checkTensorSize (expressionModel.input (0), expressionLandmarks.size() * 2);
    checkTensorSize (expressionModel.output (0), numExpressions);
}

void FaceTracker::process (const Frame& frame, TrackingResult& result)
{
    if (! frame.isValid())
        return;

    if (frame.width != std::exchange (frameWidth, frame.width) || frame.height != std::exchange (frameHeight, frame.height))
        reset();

    if (! region)
        for (const auto& face : detector.detect (frame, 1))
            region = regionAround (face.box, face.keypoints[0], face.keypoints[1]);

    if (region)
        result.face = track (frame);

    if (! result.face)
        reset();
}

std::optional<TrackedFace> FaceTracker::track (const Frame& frame)
{
    if (! (region->size > 1.0f))
        return {};

    const auto cropToFrame = region->cropToFrame (landmarkSize);
    sampleToTensor (frame, cropToFrame, landmarkSize, landmarkModel.input (0).data());
    landmarkModel.run();

    TrackedFace face;
    face.confidence = sigmoid (landmarkModel.output (1)[0]);

    if (! (face.confidence >= minPresence))
        return {};

    const auto raw = landmarkModel.output (0);
    const auto width = static_cast<float> (frame.width), height = static_cast<float> (frame.height);
    std::vector<Vec2> pixels (face.landmarks.size());

    for (std::size_t i = 0; i < face.landmarks.size(); ++i)
    {
        pixels[i] = cropToFrame.transform ({ raw[i * 3], raw[i * 3 + 1] });
        const float z = raw[i * 3 + 2] * region->size / static_cast<float> (landmarkSize);
        face.landmarks[i] = { pixels[i].x / width, pixels[i].y / height, z / width };
    }

    const auto [minX, maxX] = std::minmax_element (pixels.begin(), pixels.end(), [] (auto& a, auto& b) { return a.x < b.x; });
    const auto [minY, maxY] = std::minmax_element (pixels.begin(), pixels.end(), [] (auto& a, auto& b) { return a.y < b.y; });
    region = regionAround ({ minX->x, minY->y, maxX->x - minX->x, maxY->y - minY->y }, pixels[leftOfEyes], pixels[rightOfEyes]);

    auto input = expressionModel.input (0);

    for (std::size_t i = 0; i < expressionLandmarks.size(); ++i)
    {
        input[i * 2] = pixels[expressionLandmarks[i]].x;
        input[i * 2 + 1] = pixels[expressionLandmarks[i]].y;
    }

    expressionModel.run();
    const auto expressions = expressionModel.output (0);
    std::copy (expressions.begin(), expressions.end(), face.expressions.begin());
    return face;
}

}  // namespace wpo
