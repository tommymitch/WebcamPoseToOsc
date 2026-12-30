// Draws the landmarks that WebcamPoseToOsc sends, for a jsui object. Send it everything that
// comes out of udpreceive. Nearer landmarks are larger and more solid. The smallest and largest
// dots are fractions of the size of the hand, body or face.

autowatch = 1;
inlets = 1;
outlets = 0;
mgraphics.init();
mgraphics.relative_coords = 0;
mgraphics.autofill = 0;

var handLines = [[0, 1, 2, 3, 4], [0, 5, 6, 7, 8], [9, 10, 11, 12], [13, 14, 15, 16], [0, 17, 18, 19, 20], [5, 9, 13, 17]];
var bodyLines = [[8, 6, 5, 4, 0, 1, 2, 3, 7], [9, 10], [11, 12, 24, 23, 11], [11, 13, 15, 17, 19, 15, 21],
                 [12, 14, 16, 18, 20, 16, 22], [23, 25, 27, 29, 31, 27], [24, 26, 28, 30, 32, 28]];

var things = {
    "/face": { colour: [0.93, 0.51, 0.93], lines: [], smallest: 0.004, largest: 0.016 },
    "/body": { colour: [0.2, 0.8, 0.2], lines: bodyLines, smallest: 0.006, largest: 0.014 },
    "/hand/left": { colour: [0, 0.75, 1], lines: handLines, smallest: 0.035, largest: 0.09 },
    "/hand/right": { colour: [1, 0.65, 0], lines: handLines, smallest: 0.035, largest: 0.09 }
};

var redraw = new Task(function () { mgraphics.redraw(); }, this);
redraw.interval = 33;
redraw.repeat();

function notifydeleted() {
    redraw.cancel();
}

function anything() {
    var address = messagename;
    var end = address.lastIndexOf("/");
    var thing = things[address.substring(0, end)];
    var what = address.substring(end + 1);

    if (address === "/left" || address === "/right") {  // the mediapipe2osc format
        thing = things["/hand" + address];
        what = "landmarks";
        thing.seen = new Date().getTime();
    }

    if (!thing)
        return;

    if (what === "landmarks")
        thing.values = arrayfromargs(arguments);
    else if (what === "present" && !arguments[0])
        thing.values = null;
}

function paint() {
    var width = box.rect[2] - box.rect[0], height = box.rect[3] - box.rect[1];
    mgraphics.set_source_rgba(0.1, 0.1, 0.1, 1);
    mgraphics.rectangle(0, 0, width, height);
    mgraphics.fill();

    for (var name in things) {
        var thing = things[name];

        // The mediapipe2osc format has no message for a hand that has gone.
        if (thing.seen && new Date().getTime() - thing.seen > 300)
            thing.values = null;

        if (thing.values)
            draw(thing, width, height);
    }
}

function draw(thing, width, height) {
    var values = thing.values, nearest = Infinity, farthest = -Infinity, i, j;
    var left = width, right = 0, top = height, bottom = 0;

    for (i = 0; i + 2 < values.length; i += 3) {
        left = Math.min(left, values[i] * width);
        right = Math.max(right, values[i] * width);
        top = Math.min(top, values[i + 1] * height);
        bottom = Math.max(bottom, values[i + 1] * height);
        nearest = Math.min(nearest, values[i + 2]);
        farthest = Math.max(farthest, values[i + 2]);
    }

    var wholeSize = Math.max(right - left, bottom - top);

    mgraphics.set_source_rgba(thing.colour[0], thing.colour[1], thing.colour[2], 1);
    mgraphics.set_line_width(2);

    for (i = 0; i < thing.lines.length; i++) {
        for (j = 0; j < thing.lines[i].length; j++) {
            var n = 3 * thing.lines[i][j];

            if (j === 0)
                mgraphics.move_to(values[n] * width, values[n + 1] * height);
            else
                mgraphics.line_to(values[n] * width, values[n + 1] * height);
        }

        mgraphics.stroke();
    }

    for (i = 0; i + 2 < values.length; i += 3) {
        var nearness = farthest > nearest ? (farthest - values[i + 2]) / (farthest - nearest) : 1;
        var size = wholeSize * (thing.smallest + nearness * (thing.largest - thing.smallest));
        mgraphics.set_source_rgba(1, 1, 1, 0.35 + 0.65 * nearness);
        mgraphics.ellipse(values[i] * width - size / 2, values[i + 1] * height - size / 2, size, size);
        mgraphics.fill();
    }
}
