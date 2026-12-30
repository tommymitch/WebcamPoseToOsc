{
 "patcher": {
  "fileversion": 1,
  "appversion": {
   "major": 8,
   "minor": 1,
   "revision": 11,
   "architecture": "x64",
   "modernui": 1
  },
  "classnamespace": "box",
  "rect": [
   60.0,
   80.0,
   1190.0,
   740.0
  ],
  "default_fontsize": 12.0,
  "default_fontname": "Arial",
  "boxes": [
   {
    "box": {
     "id": "title",
     "maxclass": "comment",
     "numinlets": 1,
     "numoutlets": 0,
     "patching_rect": [
      20,
      12,
      500,
      29
     ],
     "fontsize": 20.0,
     "fontface": 1,
     "text": "WebcamPoseToOsc example"
    }
   },
   {
    "box": {
     "id": "intro",
     "maxclass": "comment",
     "numinlets": 1,
     "numoutlets": 0,
     "patching_rect": [
      20,
      44,
      900,
      20
     ],
     "text": "Start the WebcamPoseToOsc app first. The drawing and part 1 work with both of its formats. Parts 2 to 4 need Format set to Standard, with Body and Face switched on."
    }
   },
   {
    "box": {
     "id": "udp",
     "maxclass": "newobj",
     "numinlets": 1,
     "numoutlets": 1,
     "patching_rect": [
      20,
      74,
      110,
      22
     ],
     "text": "udpreceive 8000",
     "outlettype": [
      ""
     ]
    }
   },
   {
    "box": {
     "id": "udpn",
     "maxclass": "comment",
     "numinlets": 1,
     "numoutlets": 0,
     "patching_rect": [
      140,
      75,
      620,
      20
     ],
     "text": "Only one patch or program can use a port at a time. If nothing arrives, check that nothing else is using 8000."
    }
   },
   {
    "box": {
     "id": "draw",
     "maxclass": "jsui",
     "numinlets": 1,
     "numoutlets": 1,
     "patching_rect": [
      20,
      110,
      400,
      300
     ],
     "filename": "draw_landmarks.js",
     "parameter_enable": 0,
     "outlettype": [
      ""
     ]
    }
   },
   {
    "box": {
     "id": "route",
     "maxclass": "newobj",
     "numinlets": 7,
     "numoutlets": 7,
     "patching_rect": [
      450,
      110,
      560,
      22
     ],
     "text": "route /hand/right/present /hand/right/landmarks /hand/right/gesture /face/expressions /body/landmarks /right",
     "outlettype": [
      "",
      "",
      "",
      "",
      "",
      "",
      ""
     ]
    }
   },
   {
    "box": {
     "id": "h1",
     "maxclass": "comment",
     "numinlets": 1,
     "numoutlets": 0,
     "patching_rect": [
      450,
      150,
      300,
      22
     ],
     "fontface": 1,
     "fontsize": 14.0,
     "text": "1. Theremin: right index fingertip"
    }
   },
   {
    "box": {
     "id": "n1",
     "maxclass": "comment",
     "numinlets": 1,
     "numoutlets": 0,
     "patching_rect": [
      450,
      170,
      330,
      34
     ],
     "text": "Landmark 8 starts at value 3 x 8 = 24. Left and right change the pitch, up and down the volume."
    }
   },
   {
    "box": {
     "id": "tb",
     "maxclass": "newobj",
     "numinlets": 1,
     "numoutlets": 3,
     "patching_rect": [
      540,
      210,
      50,
      22
     ],
     "text": "t l b 1",
     "outlettype": [
      "",
      "",
      ""
     ]
    }
   },
   {
    "box": {
     "id": "s24",
     "maxclass": "newobj",
     "numinlets": 2,
     "numoutlets": 2,
     "patching_rect": [
      450,
      210,
      76,
      22
     ],
     "text": "zl slice 24",
     "outlettype": [
      "",
      ""
     ]
    }
   },
   {
    "box": {
     "id": "del",
     "maxclass": "newobj",
     "numinlets": 2,
     "numoutlets": 1,
     "patching_rect": [
      720,
      300,
      64,
      22
     ],
     "text": "delay 300",
     "outlettype": [
      ""
     ]
    }
   },
   {
    "box": {
     "id": "off",
     "maxclass": "message",
     "numinlets": 2,
     "numoutlets": 1,
     "patching_rect": [
      720,
      328,
      24,
      22
     ],
     "text": "0",
     "outlettype": [
      ""
     ]
    }
   },
   {
    "box": {
     "id": "s3",
     "maxclass": "newobj",
     "numinlets": 2,
     "numoutlets": 2,
     "patching_rect": [
      450,
      238,
      70,
      22
     ],
     "text": "zl slice 3",
     "outlettype": [
      "",
      ""
     ]
    }
   },
   {
    "box": {
     "id": "xyz",
     "maxclass": "newobj",
     "numinlets": 1,
     "numoutlets": 3,
     "patching_rect": [
      450,
      266,
      90,
      22
     ],
     "text": "unpack f f f",
     "outlettype": [
      "",
      "",
      ""
     ]
    }
   },
   {
    "box": {
     "id": "fx",
     "maxclass": "flonum",
     "numinlets": 1,
     "numoutlets": 2,
     "patching_rect": [
      450,
      296,
      60,
      22
     ],
     "format": 6,
     "outlettype": [
      "",
      ""
     ]
    }
   },
   {
    "box": {
     "id": "labelx",
     "maxclass": "comment",
     "numinlets": 1,
     "numoutlets": 0,
     "patching_rect": [
      450,
      318,
      30,
      20
     ],
     "text": "x"
    }
   },
   {
    "box": {
     "id": "fy",
     "maxclass": "flonum",
     "numinlets": 1,
     "numoutlets": 2,
     "patching_rect": [
      516,
      296,
      60,
      22
     ],
     "format": 6,
     "outlettype": [
      "",
      ""
     ]
    }
   },
   {
    "box": {
     "id": "labely",
     "maxclass": "comment",
     "numinlets": 1,
     "numoutlets": 0,
     "patching_rect": [
      516,
      318,
      30,
      20
     ],
     "text": "y"
    }
   },
   {
    "box": {
     "id": "fz",
     "maxclass": "flonum",
     "numinlets": 1,
     "numoutlets": 2,
     "patching_rect": [
      582,
      296,
      60,
      22
     ],
     "format": 6,
     "outlettype": [
      "",
      ""
     ]
    }
   },
   {
    "box": {
     "id": "labelz",
     "maxclass": "comment",
     "numinlets": 1,
     "numoutlets": 0,
     "patching_rect": [
      582,
      318,
      30,
      20
     ],
     "text": "z"
    }
   },
   {
    "box": {
     "id": "sx",
     "maxclass": "newobj",
     "numinlets": 6,
     "numoutlets": 1,
     "patching_rect": [
      450,
      342,
      130,
      22
     ],
     "text": "scale 0. 1. 48. 84.",
     "outlettype": [
      ""
     ]
    }
   },
   {
    "box": {
     "id": "mtof",
     "maxclass": "newobj",
     "numinlets": 1,
     "numoutlets": 1,
     "patching_rect": [
      450,
      370,
      42,
      22
     ],
     "text": "mtof",
     "outlettype": [
      ""
     ]
    }
   },
   {
    "box": {
     "id": "px",
     "maxclass": "newobj",
     "numinlets": 2,
     "numoutlets": 1,
     "patching_rect": [
      450,
      398,
      60,
      22
     ],
     "text": "pack f 40",
     "outlettype": [
      ""
     ]
    }
   },
   {
    "box": {
     "id": "lx",
     "maxclass": "newobj",
     "numinlets": 2,
     "numoutlets": 2,
     "patching_rect": [
      450,
      426,
      42,
      22
     ],
     "text": "line~",
     "outlettype": [
      "",
      ""
     ]
    }
   },
   {
    "box": {
     "id": "osc",
     "maxclass": "newobj",
     "numinlets": 2,
     "numoutlets": 1,
     "patching_rect": [
      450,
      454,
      50,
      22
     ],
     "text": "cycle~",
     "outlettype": [
      ""
     ]
    }
   },
   {
    "box": {
     "id": "sy",
     "maxclass": "newobj",
     "numinlets": 6,
     "numoutlets": 1,
     "patching_rect": [
      590,
      342,
      116,
      22
     ],
     "text": "scale 1. 0. 0. 1.",
     "outlettype": [
      ""
     ]
    }
   },
   {
    "box": {
     "id": "cy",
     "maxclass": "newobj",
     "numinlets": 3,
     "numoutlets": 1,
     "patching_rect": [
      590,
      370,
      66,
      22
     ],
     "text": "clip 0. 1.",
     "outlettype": [
      ""
     ]
    }
   },
   {
    "box": {
     "id": "py",
     "maxclass": "newobj",
     "numinlets": 2,
     "numoutlets": 1,
     "patching_rect": [
      590,
      398,
      60,
      22
     ],
     "text": "pack f 40",
     "outlettype": [
      ""
     ]
    }
   },
   {
    "box": {
     "id": "ly",
     "maxclass": "newobj",
     "numinlets": 2,
     "numoutlets": 2,
     "patching_rect": [
      590,
      426,
      42,
      22
     ],
     "text": "line~",
     "outlettype": [
      "",
      ""
     ]
    }
   },
   {
    "box": {
     "id": "pp",
     "maxclass": "newobj",
     "numinlets": 2,
     "numoutlets": 1,
     "patching_rect": [
      720,
      398,
      66,
      22
     ],
     "text": "pack f 100",
     "outlettype": [
      ""
     ]
    }
   },
   {
    "box": {
     "id": "npp",
     "maxclass": "comment",
     "numinlets": 1,
     "numoutlets": 0,
     "patching_rect": [
      715,
      362,
      90,
      34
     ],
     "text": "quiet when the hand has gone"
    }
   },
   {
    "box": {
     "id": "lp",
     "maxclass": "newobj",
     "numinlets": 2,
     "numoutlets": 2,
     "patching_rect": [
      720,
      426,
      42,
      22
     ],
     "text": "line~",
     "outlettype": [
      "",
      ""
     ]
    }
   },
   {
    "box": {
     "id": "m1",
     "maxclass": "newobj",
     "numinlets": 2,
     "numoutlets": 1,
     "patching_rect": [
      450,
      482,
      34,
      22
     ],
     "text": "*~",
     "outlettype": [
      ""
     ]
    }
   },
   {
    "box": {
     "id": "m2",
     "maxclass": "newobj",
     "numinlets": 2,
     "numoutlets": 1,
     "patching_rect": [
      450,
      510,
      34,
      22
     ],
     "text": "*~",
     "outlettype": [
      ""
     ]
    }
   },
   {
    "box": {
     "id": "m3",
     "maxclass": "newobj",
     "numinlets": 2,
     "numoutlets": 1,
     "patching_rect": [
      450,
      538,
      50,
      22
     ],
     "text": "*~ 0.2",
     "outlettype": [
      ""
     ]
    }
   },
   {
    "box": {
     "id": "dac",
     "maxclass": "ezdac~",
     "numinlets": 2,
     "numoutlets": 0,
     "patching_rect": [
      450,
      568,
      45,
      45
     ]
    }
   },
   {
    "box": {
     "id": "ndac",
     "maxclass": "comment",
     "numinlets": 1,
     "numoutlets": 0,
     "patching_rect": [
      502,
      580,
      200,
      20
     ],
     "text": "Click to switch the sound on"
    }
   },
   {
    "box": {
     "id": "h2",
     "maxclass": "comment",
     "numinlets": 1,
     "numoutlets": 0,
     "patching_rect": [
      830,
      150,
      300,
      22
     ],
     "fontface": 1,
     "fontsize": 14.0,
     "text": "2. Gestures of the right hand"
    }
   },
   {
    "box": {
     "id": "ug",
     "maxclass": "newobj",
     "numinlets": 1,
     "numoutlets": 2,
     "patching_rect": [
      830,
      180,
      76,
      22
     ],
     "text": "unpack s f",
     "outlettype": [
      "",
      ""
     ]
    }
   },
   {
    "box": {
     "id": "gs",
     "maxclass": "newobj",
     "numinlets": 1,
     "numoutlets": 1,
     "patching_rect": [
      830,
      210,
      80,
      22
     ],
     "text": "prepend set",
     "outlettype": [
      ""
     ]
    }
   },
   {
    "box": {
     "id": "gm",
     "maxclass": "message",
     "numinlets": 2,
     "numoutlets": 1,
     "patching_rect": [
      830,
      240,
      110,
      22
     ],
     "text": "None",
     "outlettype": [
      ""
     ]
    }
   },
   {
    "box": {
     "id": "gf",
     "maxclass": "flonum",
     "numinlets": 1,
     "numoutlets": 2,
     "patching_rect": [
      950,
      240,
      60,
      22
     ],
     "format": 6,
     "outlettype": [
      "",
      ""
     ]
    }
   },
   {
    "box": {
     "id": "ngf",
     "maxclass": "comment",
     "numinlets": 1,
     "numoutlets": 0,
     "patching_rect": [
      1012,
      241,
      50,
      20
     ],
     "text": "score"
    }
   },
   {
    "box": {
     "id": "gc",
     "maxclass": "newobj",
     "numinlets": 2,
     "numoutlets": 2,
     "patching_rect": [
      830,
      272,
      64,
      22
     ],
     "text": "zl change",
     "outlettype": [
      "",
      ""
     ]
    }
   },
   {
    "box": {
     "id": "sel",
     "maxclass": "newobj",
     "numinlets": 1,
     "numoutlets": 5,
     "patching_rect": [
      830,
      300,
      250,
      22
     ],
     "text": "sel Thumb_Up Victory Open_Palm Closed_Fist",
     "outlettype": [
      "",
      "",
      "",
      "",
      ""
     ]
    }
   },
   {
    "box": {
     "id": "b0",
     "maxclass": "button",
     "numinlets": 1,
     "numoutlets": 1,
     "patching_rect": [
      830,
      330,
      24,
      24
     ],
     "outlettype": [
      ""
     ]
    }
   },
   {
    "box": {
     "id": "nb0",
     "maxclass": "comment",
     "numinlets": 1,
     "numoutlets": 0,
     "patching_rect": [
      820,
      356,
      64,
      20
     ],
     "text": "thumb up"
    }
   },
   {
    "box": {
     "id": "b1",
     "maxclass": "button",
     "numinlets": 1,
     "numoutlets": 1,
     "patching_rect": [
      892,
      330,
      24,
      24
     ],
     "outlettype": [
      ""
     ]
    }
   },
   {
    "box": {
     "id": "nb1",
     "maxclass": "comment",
     "numinlets": 1,
     "numoutlets": 0,
     "patching_rect": [
      882,
      356,
      64,
      20
     ],
     "text": "victory"
    }
   },
   {
    "box": {
     "id": "b2",
     "maxclass": "button",
     "numinlets": 1,
     "numoutlets": 1,
     "patching_rect": [
      954,
      330,
      24,
      24
     ],
     "outlettype": [
      ""
     ]
    }
   },
   {
    "box": {
     "id": "nb2",
     "maxclass": "comment",
     "numinlets": 1,
     "numoutlets": 0,
     "patching_rect": [
      944,
      356,
      64,
      20
     ],
     "text": "open palm"
    }
   },
   {
    "box": {
     "id": "b3",
     "maxclass": "button",
     "numinlets": 1,
     "numoutlets": 1,
     "patching_rect": [
      1016,
      330,
      24,
      24
     ],
     "outlettype": [
      ""
     ]
    }
   },
   {
    "box": {
     "id": "nb3",
     "maxclass": "comment",
     "numinlets": 1,
     "numoutlets": 0,
     "patching_rect": [
      1006,
      356,
      64,
      20
     ],
     "text": "fist"
    }
   },
   {
    "box": {
     "id": "ngc",
     "maxclass": "comment",
     "numinlets": 1,
     "numoutlets": 0,
     "patching_rect": [
      830,
      378,
      270,
      20
     ],
     "text": "Each button bangs once when its gesture starts."
    }
   },
   {
    "box": {
     "id": "h3",
     "maxclass": "comment",
     "numinlets": 1,
     "numoutlets": 0,
     "patching_rect": [
      830,
      420,
      300,
      22
     ],
     "fontface": 1,
     "fontsize": 14.0,
     "text": "3. Face expressions, 0 to 1"
    }
   },
   {
    "box": {
     "id": "n3",
     "maxclass": "comment",
     "numinlets": 1,
     "numoutlets": 0,
     "patching_rect": [
      830,
      440,
      330,
      34
     ],
     "text": "zl mth counts from 1, and the list in the README from 0, so mouthSmileLeft (44) is 45 here."
    }
   },
   {
    "box": {
     "id": "e0",
     "maxclass": "newobj",
     "numinlets": 2,
     "numoutlets": 2,
     "patching_rect": [
      830,
      480,
      72,
      22
     ],
     "text": "zl mth 45",
     "outlettype": [
      "",
      ""
     ]
    }
   },
   {
    "box": {
     "id": "ef0",
     "maxclass": "flonum",
     "numinlets": 1,
     "numoutlets": 2,
     "patching_rect": [
      830,
      508,
      60,
      22
     ],
     "format": 6,
     "outlettype": [
      "",
      ""
     ]
    }
   },
   {
    "box": {
     "id": "ne0",
     "maxclass": "comment",
     "numinlets": 1,
     "numoutlets": 0,
     "patching_rect": [
      830,
      530,
      120,
      20
     ],
     "text": "smile, left side"
    }
   },
   {
    "box": {
     "id": "e1",
     "maxclass": "newobj",
     "numinlets": 2,
     "numoutlets": 2,
     "patching_rect": [
      960,
      480,
      72,
      22
     ],
     "text": "zl mth 26",
     "outlettype": [
      "",
      ""
     ]
    }
   },
   {
    "box": {
     "id": "ef1",
     "maxclass": "flonum",
     "numinlets": 1,
     "numoutlets": 2,
     "patching_rect": [
      960,
      508,
      60,
      22
     ],
     "format": 6,
     "outlettype": [
      "",
      ""
     ]
    }
   },
   {
    "box": {
     "id": "ne1",
     "maxclass": "comment",
     "numinlets": 1,
     "numoutlets": 0,
     "patching_rect": [
      960,
      530,
      120,
      20
     ],
     "text": "jaw open"
    }
   },
   {
    "box": {
     "id": "h4",
     "maxclass": "comment",
     "numinlets": 1,
     "numoutlets": 0,
     "patching_rect": [
      830,
      565,
      300,
      22
     ],
     "fontface": 1,
     "fontsize": 14.0,
     "text": "4. Body: left wrist"
    }
   },
   {
    "box": {
     "id": "w1",
     "maxclass": "newobj",
     "numinlets": 2,
     "numoutlets": 2,
     "patching_rect": [
      830,
      592,
      76,
      22
     ],
     "text": "zl slice 45",
     "outlettype": [
      "",
      ""
     ]
    }
   },
   {
    "box": {
     "id": "w2",
     "maxclass": "newobj",
     "numinlets": 2,
     "numoutlets": 2,
     "patching_rect": [
      830,
      620,
      70,
      22
     ],
     "text": "zl slice 3",
     "outlettype": [
      "",
      ""
     ]
    }
   },
   {
    "box": {
     "id": "w3",
     "maxclass": "newobj",
     "numinlets": 1,
     "numoutlets": 3,
     "patching_rect": [
      830,
      648,
      90,
      22
     ],
     "text": "unpack f f f",
     "outlettype": [
      "",
      "",
      ""
     ]
    }
   },
   {
    "box": {
     "id": "wx",
     "maxclass": "flonum",
     "numinlets": 1,
     "numoutlets": 2,
     "patching_rect": [
      830,
      676,
      60,
      22
     ],
     "format": 6,
     "outlettype": [
      "",
      ""
     ]
    }
   },
   {
    "box": {
     "id": "nwx",
     "maxclass": "comment",
     "numinlets": 1,
     "numoutlets": 0,
     "patching_rect": [
      830,
      698,
      30,
      20
     ],
     "text": "x"
    }
   },
   {
    "box": {
     "id": "wy",
     "maxclass": "flonum",
     "numinlets": 1,
     "numoutlets": 2,
     "patching_rect": [
      896,
      676,
      60,
      22
     ],
     "format": 6,
     "outlettype": [
      "",
      ""
     ]
    }
   },
   {
    "box": {
     "id": "nwy",
     "maxclass": "comment",
     "numinlets": 1,
     "numoutlets": 0,
     "patching_rect": [
      896,
      698,
      30,
      20
     ],
     "text": "y"
    }
   },
   {
    "box": {
     "id": "wz",
     "maxclass": "flonum",
     "numinlets": 1,
     "numoutlets": 2,
     "patching_rect": [
      962,
      676,
      60,
      22
     ],
     "format": 6,
     "outlettype": [
      "",
      ""
     ]
    }
   },
   {
    "box": {
     "id": "nwz",
     "maxclass": "comment",
     "numinlets": 1,
     "numoutlets": 0,
     "patching_rect": [
      962,
      698,
      30,
      20
     ],
     "text": "z"
    }
   },
   {
    "box": {
     "id": "h5",
     "maxclass": "comment",
     "numinlets": 1,
     "numoutlets": 0,
     "patching_rect": [
      20,
      440,
      300,
      22
     ],
     "fontface": 1,
     "fontsize": 14.0,
     "text": "A shortcut: messages for single points"
    }
   },
   {
    "box": {
     "id": "n5",
     "maxclass": "comment",
     "numinlets": 1,
     "numoutlets": 0,
     "patching_rect": [
      20,
      462,
      400,
      34
     ],
     "text": "In the app, open \"Choose what to send...\" and tick these three. They then arrive on their own, with no counting."
    }
   },
   {
    "box": {
     "id": "r2",
     "maxclass": "newobj",
     "numinlets": 4,
     "numoutlets": 4,
     "patching_rect": [
      20,
      502,
      400,
      22
     ],
     "text": "route /hand/right/index/tip /face/expression/mouthSmileLeft /body/left/wrist",
     "outlettype": [
      "",
      "",
      "",
      ""
     ]
    }
   },
   {
    "box": {
     "id": "t1",
     "maxclass": "newobj",
     "numinlets": 1,
     "numoutlets": 3,
     "patching_rect": [
      20,
      532,
      90,
      22
     ],
     "text": "unpack f f f",
     "outlettype": [
      "",
      "",
      ""
     ]
    }
   },
   {
    "box": {
     "id": "tf",
     "maxclass": "flonum",
     "numinlets": 1,
     "numoutlets": 2,
     "patching_rect": [
      20,
      560,
      60,
      22
     ],
     "format": 6,
     "outlettype": [
      "",
      ""
     ]
    }
   },
   {
    "box": {
     "id": "ntf",
     "maxclass": "comment",
     "numinlets": 1,
     "numoutlets": 0,
     "patching_rect": [
      20,
      582,
      90,
      20
     ],
     "text": "fingertip x"
    }
   },
   {
    "box": {
     "id": "sf",
     "maxclass": "flonum",
     "numinlets": 1,
     "numoutlets": 2,
     "patching_rect": [
      145,
      560,
      60,
      22
     ],
     "format": 6,
     "outlettype": [
      "",
      ""
     ]
    }
   },
   {
    "box": {
     "id": "nsf",
     "maxclass": "comment",
     "numinlets": 1,
     "numoutlets": 0,
     "patching_rect": [
      145,
      582,
      90,
      20
     ],
     "text": "smile"
    }
   },
   {
    "box": {
     "id": "t3",
     "maxclass": "newobj",
     "numinlets": 1,
     "numoutlets": 3,
     "patching_rect": [
      270,
      532,
      90,
      22
     ],
     "text": "unpack f f f",
     "outlettype": [
      "",
      "",
      ""
     ]
    }
   },
   {
    "box": {
     "id": "wf",
     "maxclass": "flonum",
     "numinlets": 1,
     "numoutlets": 2,
     "patching_rect": [
      270,
      560,
      60,
      22
     ],
     "format": 6,
     "outlettype": [
      "",
      ""
     ]
    }
   },
   {
    "box": {
     "id": "nwf",
     "maxclass": "comment",
     "numinlets": 1,
     "numoutlets": 0,
     "patching_rect": [
      270,
      582,
      110,
      20
     ],
     "text": "wrist height (y)"
    }
   }
  ],
  "lines": [
   {
    "patchline": {
     "source": [
      "udp",
      0
     ],
     "destination": [
      "draw",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "udp",
      0
     ],
     "destination": [
      "route",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "route",
      1
     ],
     "destination": [
      "tb",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "route",
      5
     ],
     "destination": [
      "tb",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "tb",
      0
     ],
     "destination": [
      "s24",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "tb",
      1
     ],
     "destination": [
      "del",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "del",
      0
     ],
     "destination": [
      "off",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "s24",
      1
     ],
     "destination": [
      "s3",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "s3",
      0
     ],
     "destination": [
      "xyz",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "xyz",
      0
     ],
     "destination": [
      "fx",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "xyz",
      1
     ],
     "destination": [
      "fy",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "xyz",
      2
     ],
     "destination": [
      "fz",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "fx",
      0
     ],
     "destination": [
      "sx",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "sx",
      0
     ],
     "destination": [
      "mtof",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mtof",
      0
     ],
     "destination": [
      "px",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "px",
      0
     ],
     "destination": [
      "lx",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "lx",
      0
     ],
     "destination": [
      "osc",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "fy",
      0
     ],
     "destination": [
      "sy",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "sy",
      0
     ],
     "destination": [
      "cy",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "cy",
      0
     ],
     "destination": [
      "py",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "py",
      0
     ],
     "destination": [
      "ly",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "tb",
      2
     ],
     "destination": [
      "pp",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "off",
      0
     ],
     "destination": [
      "pp",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "pp",
      0
     ],
     "destination": [
      "lp",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "osc",
      0
     ],
     "destination": [
      "m1",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "ly",
      0
     ],
     "destination": [
      "m1",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "m1",
      0
     ],
     "destination": [
      "m2",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "lp",
      0
     ],
     "destination": [
      "m2",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "m2",
      0
     ],
     "destination": [
      "m3",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "m3",
      0
     ],
     "destination": [
      "dac",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "m3",
      0
     ],
     "destination": [
      "dac",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "route",
      2
     ],
     "destination": [
      "ug",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "ug",
      0
     ],
     "destination": [
      "gs",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "gs",
      0
     ],
     "destination": [
      "gm",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "ug",
      1
     ],
     "destination": [
      "gf",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "ug",
      0
     ],
     "destination": [
      "gc",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "gc",
      0
     ],
     "destination": [
      "sel",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "sel",
      0
     ],
     "destination": [
      "b0",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "sel",
      1
     ],
     "destination": [
      "b1",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "sel",
      2
     ],
     "destination": [
      "b2",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "sel",
      3
     ],
     "destination": [
      "b3",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "route",
      3
     ],
     "destination": [
      "e0",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "e0",
      0
     ],
     "destination": [
      "ef0",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "route",
      3
     ],
     "destination": [
      "e1",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "e1",
      0
     ],
     "destination": [
      "ef1",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "route",
      4
     ],
     "destination": [
      "w1",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "w1",
      1
     ],
     "destination": [
      "w2",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "w2",
      0
     ],
     "destination": [
      "w3",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "w3",
      0
     ],
     "destination": [
      "wx",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "w3",
      1
     ],
     "destination": [
      "wy",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "w3",
      2
     ],
     "destination": [
      "wz",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "udp",
      0
     ],
     "destination": [
      "r2",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "r2",
      0
     ],
     "destination": [
      "t1",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "t1",
      0
     ],
     "destination": [
      "tf",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "r2",
      1
     ],
     "destination": [
      "sf",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "r2",
      2
     ],
     "destination": [
      "t3",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "t3",
      1
     ],
     "destination": [
      "wf",
      0
     ]
    }
   }
  ]
 }
}