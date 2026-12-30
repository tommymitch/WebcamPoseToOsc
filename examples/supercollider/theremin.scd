/*
A theremin played with your right index fingertip, using WebcamPoseToOsc.

Left and right change the pitch, up and down the volume. In the Standard format, a smile adds
vibrato (switch on Face in the app), and gestures play drum sounds.

Click inside the outer brackets and press Cmd-Return (Ctrl-Return on Windows and Linux).
Press Cmd-. (Ctrl-.) to stop.
*/
(
var port = 8000;
var indexFingerTip = 8;
var smileLeft = 44;
var drums = (Thumb_Up: 60, Victory: 90, Open_Palm: 140, Closed_Fist: 45);  // gesture: frequency
var lastSeen = 0, lastGesture;

if(thisProcess.openUDPPort(port).not) {
	"Port % is taken. Close the other program that uses it, then run this again.".format(port).error;
};

s.waitForBoot {
	var theremin, move;

	SynthDef(\theremin, { |freq = 220, amp = 0, smile = 0|
		var vibrato = SinOsc.kr(6, 0, smile.lag(0.2)).midiratio;
		var sound = SinOsc.ar(freq.lag(0.05) * vibrato) * amp.lag(0.05) * 0.2;
		Out.ar(0, sound ! 2);
	}).add;

	SynthDef(\drum, { |freq = 60|
		var envelope = EnvGen.kr(Env.perc(0.002, 0.4), doneAction: 2);
		Out.ar(0, SinOsc.ar(freq * (1 + envelope)) * envelope * 0.4 ! 2);
	}).add;

	s.sync;
	theremin = Synth(\theremin);

	// The message is the address, then x, y, z of landmark 0, then of landmark 1, and so on.
	move = { |message|
		var x = message[1 + (3 * indexFingerTip)];
		var y = message[2 + (3 * indexFingerTip)];
		theremin.set(\freq, x.linlin(0, 1, 48, 84).midicps, \amp, y.linlin(0, 1, 1, 0));
		lastSeen = Main.elapsedTime;
	};

	OSCdef(\hand, move, '/hand/right/landmarks', recvPort: port);
	OSCdef(\oldHand, move, '/right', recvPort: port);  // the mediapipe2osc format

	OSCdef(\smile, { |message| theremin.set(\smile, message[1 + smileLeft]) }, '/face/expressions', recvPort: port);

	OSCdef(\gesture, { |message|
		var gesture = message[1];

		if(gesture != lastGesture and: { drums[gesture].notNil }) {
			Synth(\drum, [\freq, drums[gesture]]);
		};

		lastGesture = gesture;
	}, '/hand/right/gesture', recvPort: port);

	// Nothing is sent for a hand that has gone, so go quiet when the messages stop.
	loop {
		if(Main.elapsedTime - lastSeen > 0.3) {
			theremin.set(\amp, 0);
			lastGesture = nil;
		};
		0.1.wait;
	};
};
)
