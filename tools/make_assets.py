#!/usr/bin/env python3
"""Draws the sample games' image and makes their sounds. Needs only Python.

L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
File: tools/make_assets.py

The results are already in the samples folder. Run this only to change them:
    python3 tools/make_assets.py
"""

# Everything here comes with Python, so there is nothing to install.
import math
import random
import struct
import wave
import zlib
from pathlib import Path

# The samples folder, found from the place where this file is.
SAMPLES = Path(__file__).resolve().parent.parent / "samples"

# The picture has 11 tiles across and 3 down, each of 16 by 16 pixels.
WIDTH, HEIGHT = 176, 48

# IF YOU ARE NEW TO PYTHON
# It looks quite different from C++. There are no curly brackets: the lines that
# belong together are INDENTED, which means moved to the right. There are no
# types in front of the names either, and no semicolons.
#
# HOW THE PICTURES ARE MADE
# You could draw them in any paint program, and you should, if you want them to
# look better! We draw them with code so that you can see that a picture is only
# a table of numbers, and nothing more.
#
# A list of rows, and each row is a list of pixels. A pixel is four numbers:
# red, green, blue and alpha. We start with a picture that is fully see-through.
pixels = [[(0, 0, 0, 0)] * WIDTH for _ in range(HEIGHT)]


# Fills a rectangle. (*color, 255) adds a solid alpha to the three colours.
def rect(x, y, w, h, color):
    # range(a, b) counts from a up to, but not including, b. So these two loops
    # visit every pixel of the rectangle, row by row.
    for py in range(y, y + h):
        for px in range(x, x + w):
            pixels[py][px] = (*color, 255)


# Fills an oval. A point is inside a circle if x*x + y*y is at most 1, after
# dividing by the radius. With two radii, the circle becomes an oval.
def ellipse(cx, cy, rx, ry, color):
    # Look only at the pixels near the oval, and not at the whole picture.
    for py in range(int(cy - ry), int(cy + ry) + 1):
        for px in range(int(cx - rx), int(cx + rx) + 1):
            if ((px + 0.5 - cx) / rx) ** 2 + ((py + 0.5 - cy) / ry) ** 2 <= 1:
                pixels[py][px] = (*color, 255)


# Brown, with a few darker spots.
def dirt(x, y):
    # The three numbers are red, green and blue. This mixture looks brown.
    rect(x, y, 16, 16, (134, 89, 58))

    # A list of places. The loop takes them one at a time.
    for dx, dy in [(2, 3), (9, 6), (5, 11), (13, 13), (12, 1)]:
        rect(x + dx, y + dy, 2, 2, (110, 70, 46))


# The top row of the picture: things that belong to the level.
def draw_tiles():
    dirt(0, 0)

    # Grass: a green strip on top, with a lighter edge, and blades hanging down.
    rect(0, 0, 16, 5, (88, 170, 72))
    rect(0, 0, 16, 2, (124, 204, 92))
    for x in (1, 6, 11):
        rect(x, 5, 3, 2, (88, 170, 72))

    # The second tile is dirt without any grass.
    dirt(16, 0)

    # A dark square with a lighter one inside it, which leaves a dark frame.
    #
    # Crate
    rect(32, 0, 16, 16, (120, 78, 40))
    rect(34, 2, 12, 12, (190, 136, 76))

    # Two diagonal lines, which make the cross on the crate.
    for i in range(12):
        rect(34 + i, 2 + i, 1, 1, (120, 78, 40))
        rect(45 - i, 2 + i, 1, 1, (120, 78, 40))

    # Two spikes, side by side, in one tile.
    #
    # Spikes
    for left in (48, 56):
        # Each spike begins narrow at the top, and gets wider on the way down.
        for row in range(10):
            half = row * 4 // 10
            rect(left + 3 - half, 6 + row, 2 + 2 * half, 1, (188, 196, 210))
        rect(left + 3, 6, 1, 9, (240, 244, 250))

    # The platform is two tiles wide and half a tile high, with two rivets.
    #
    # Moving platform
    rect(64, 0, 32, 8, (92, 98, 128))
    rect(64, 0, 32, 2, (160, 168, 200))
    for x in (67, 91):
        rect(x, 4, 2, 2, (50, 54, 76))

    # First the pole, and then the cloth.
    #
    # Flag
    rect(98, 0, 2, 16, (90, 70, 60))

    # The flag is a triangle: rows in the middle are the longest.
    for row in range(8):
        rect(100, 1 + row, 10 - abs(row - 3) * 2, 1, (226, 66, 74))

    # A coin that spins looks wide, then narrow, then wide again. enumerate()
    # counts for us: frame is 0, 1, 2, 3 while rx is 6, 4, 1.5, 4.
    #
    # Coin: four frames of a spin
    for frame, rx in enumerate((6, 4, 1.5, 4)):
        cx = 112 + frame * 16 + 8
        ellipse(cx, 8, rx, 6, (222, 158, 38))

        # A lighter middle, unless the coin is seen from the side.
        if rx > 2:
            ellipse(cx, 8, rx - 1.5, 4.5, (255, 214, 82))


# Draws one picture of the player. "legs" says where each leg is, and how long.
def draw_player(frame, legs):
    # Each picture is one tile further to the right, in the second row.
    x, y = frame * 16, 16
    rect(x + 4, y + 1, 8, 6, (250, 208, 166))   # head
    rect(x + 4, y + 0, 8, 2, (96, 60, 44))      # hair
    rect(x + 4, y + 2, 1, 2, (96, 60, 44))
    rect(x + 9, y + 3, 1, 2, (40, 36, 50))      # eye, facing right
    rect(x + 4, y + 7, 8, 5, (58, 108, 204))    # shirt
    rect(x + 7, y + 8, 2, 3, (250, 208, 166))   # arm

    # Two dark rectangles for the legs.
    for leg_x, height in legs:
        rect(x + leg_x, y + 12, 3, height, (54, 50, 74))


# The middle row is the player: standing, four steps of running, and jumping.
def draw_characters():
    # Each pair is how far the leg is from the left, and how long it is.
    draw_player(0, [(4, 4), (9, 4)])
    draw_player(1, [(3, 4), (10, 3)])
    draw_player(2, [(5, 4), (8, 4)])
    draw_player(3, [(3, 3), (10, 4)])
    draw_player(4, [(5, 4), (8, 4)])
    draw_player(5, [(3, 2), (10, 3)])

    # The bottom row has two pictures of the slime, tall and squashed. Switching
    # between them makes it wobble.
    for frame, squash in enumerate((0, 2)):  # slime
        x = frame * 16

        # The higher the number, the further down, because y points down in
        # pictures.
        top = 37 + squash
        for row in range(top, 48):
            t = (row - top) / (48 - top)

            # The square root makes a rounded shape, narrow on top and wide
            # below.
            half = int(3 + 4 * math.sqrt(t))
            rect(x + 8 - half, row, half * 2, 1, (104, 190, 104))

        # Two eyes.
        rect(x + 4, top + 4, 2, 2, (30, 50, 36))
        rect(x + 8, top + 4, 2, 2, (30, 50, 36))

    # The stripe makes it easy to see that the ball is rolling.
    #
    # Ball
    ellipse(56, 40, 7.5, 7.5, (232, 92, 84))
    rect(49, 39, 14, 2, (255, 236, 220))


# Writes the picture as a PNG file. A PNG is a list of "chunks", and each one
# has a length, a name, its data, and a checksum to detect damage.
def save_png(path):
    # struct.pack turns a number into bytes. ">I" is a 4-byte whole number, with
    # the largest part first, as the PNG standard asks for.
    def chunk(kind, data):
        # The checksum (CRC) covers the name and the data. A program that opens
        # the file works it out again. If the results differ, the file is
        # damaged.
        body = kind + data
        return struct.pack(">I", len(data)) + body + struct.pack(">I", zlib.crc32(body))

    # All rows, one after another. The 0 in front of each means "no filter".
    raw = b"".join(b"\0" + b"".join(bytes(p) for p in row) for row in pixels)

    # The size, and then: 8 bits per colour, and type 6, which is red, green,
    # blue and alpha.
    header = struct.pack(">IIBBBBB", WIDTH, HEIGHT, 8, 6, 0, 0, 0)

    # Every PNG file begins with the same 8 bytes. Then come three chunks: the
    # header, the compressed picture, and the end.
    path.write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", header)
                     + chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b""))


# Makes a sound from nothing. Sound is air that wobbles, and a loudspeaker makes
# the air wobble by moving in and out. All we have to do is to write down where
# the loudspeaker should be, 44,100 times for each second.
def save_sound(path, notes, noise=0.0):
    """Each note is (start pitch, end pitch, seconds). Pitches are in hertz."""

    # How many numbers there are for one second of sound.
    rate = 44100

    # An empty list, to which we add one number at a time.
    samples = []

    # Notes are played one after another.
    for start, end, seconds in notes:
        # "Phase" says how far we are within the current wave. When it passes a
        # whole number, the next wave begins. A higher pitch makes it grow
        # faster.
        phase = 0.0

        # How many numbers this note needs.
        count = int(rate * seconds)
        for i in range(count):
            # t goes from 0 to 1 during the note. The pitch slides from start to
            # end.
            t = i / count
            phase += (start + (end - start) * t) / rate

            # A square wave jumps between two values. It gives the buzzing sound
            # that old games are known for. Mixing in random numbers makes it
            # sound rough.
            square = 1.0 if phase % 1 < 0.5 else -1.0
            value = square * (1 - noise) + random.uniform(-1, 1) * noise

            # (1 - t) makes the note fade away. 9000 is the volume, out of
            # 32767.
            samples.append(int(value * (1 - t) * 9000))

    # Python knows how to write .wav files. "with" closes the file for us.
    with wave.open(str(path), "wb") as file:
        # One channel (mono), 2 bytes for each number, and 44,100 numbers a
        # second.
        file.setnchannels(1)
        file.setsampwidth(2)
        file.setframerate(rate)
        file.writeframes(struct.pack(f"<{len(samples)}h", *samples))


# HOW TO WRITE A TUNE
# Each word is half a beat long:
# - "C4" is a note. The letter is its name, and the number says how high it is.
#   C4 is in the middle of a piano, and C5 is the next C above it.
# - "." makes the note before it longer.
# - "-" is silence.
#
# Python joins pieces of text that follow one another, just like C++. So there
# is one line for each bar. Change some notes, and run this file again!
MELODY = (
    "E4 G4 C5 .  B4 G4 E4 .  "
    "A4 .  C5 A4 E4 .  -  -  "
    "F4 A4 C5 .  D5 C5 A4 .  "
    "G4 .  B4 D5 B4 .  G4 .  "
    "E4 G4 C5 .  E5 D5 C5 .  "
    "A4 C5 E5 .  C5 .  A4 .  "
    "A4 .  G4 .  F4 .  A4 .  "
    "B4 .  D5 .  G4 .  -  -  "
)

# The low notes, which are played at the same time.
BASS = (
    "C3 .  G3 .  C3 .  G3 .  "
    "A2 .  E3 .  A2 .  E3 .  "
    "F2 .  C3 .  F2 .  C3 .  "
    "G2 .  D3 .  G2 .  D3 .  "
) * 2


# Returns the pitch of a note, in hertz.
def pitch(note):
    # How many steps each note is above C. On a piano, a step is the next key,
    # black or white.
    steps = {"C": 0, "D": 2, "E": 4, "F": 5, "G": 7, "A": 9, "B": 11}[note[0]]

    # A4 is 440 hertz. Twelve steps up doubles the pitch, so one step multiplies
    # it by the twelfth root of 2.
    octave = int(note[1])
    return 440 * 2 ** ((steps - 9) / 12 + octave - 4)


# Adds one tune to the samples, so that several can sound together.
def add_tune(samples, rate, tune, step, volume):
    words = tune.split()
    for start, word in enumerate(words):
        if word in ".-":
            continue

        # Count the dots after the note, to find out how long it is.
        length = 1
        while start + length < len(words) and words[start + length] == ".":
            length += 1

        first = int(start * step * rate)
        count = int(length * step * rate)
        for i in range(count):
            # A triangle wave goes up and down in straight lines. It sounds
            # softer than the square wave of the other sounds, like a flute.
            phase = i * pitch(word) / rate % 1
            triangle = 4 * abs(phase - 0.5) - 1

            # The first moment gets louder, and the rest fades away. Without
            # this, every note would begin with a click.
            loudness = min(1, i / (0.005 * rate)) * (1 - i / count)

            # Adding two sounds is all it takes to hear both.
            samples[first + i] += triangle * loudness * volume


# Makes the music. The loop has no gap, because every note has faded to nothing
# by the end.
def save_music(path):
    # Half as many numbers per second as for the sounds. That is enough for soft
    # notes, and the file is only half as large.
    rate = 22050

    # Half a beat, in seconds. A smaller number makes the music faster.
    step = 0.22
    samples = [0.0] * int(len(MELODY.split()) * step * rate + 1)
    add_tune(samples, rate, MELODY, step, 7000)
    add_tune(samples, rate, BASS, step, 6000)

    with wave.open(str(path), "wb") as file:
        file.setnchannels(1)
        file.setsampwidth(2)
        file.setframerate(rate)
        file.writeframes(struct.pack(f"<{len(samples)}h", *(int(s) for s in samples)))


# Everything is put together here.
def main():
    # Random, but the same every time, so that the files do not change for no
    # reason whenever somebody runs this.
    random.seed(1)

    # Make sure that the folders exist. exist_ok means that it does not matter
    # if they are there already.
    platformer = SAMPLES / "platformer" / "assets"
    pong = SAMPLES / "pong" / "assets"
    platformer.mkdir(parents=True, exist_ok=True)
    pong.mkdir(parents=True, exist_ok=True)

    # First the picture...
    draw_tiles()
    draw_characters()
    save_png(platformer / "tiles.png")

    # ...and then the sounds. Going up sounds cheerful, and going down sounds
    # sad.
    save_sound(platformer / "jump.wav", [(260, 620, 0.16)])
    save_sound(platformer / "coin.wav", [(988, 988, 0.07), (1319, 1319, 0.22)])
    save_sound(platformer / "stomp.wav", [(320, 70, 0.14)], noise=0.4)
    save_sound(platformer / "hurt.wav", [(420, 90, 0.35)], noise=0.2)
    save_sound(platformer / "win.wav", [(523, 523, 0.1), (659, 659, 0.1), (784, 784, 0.1), (1047, 1047, 0.3)])

    # This one plays all the time, so it is quieter and softer than the others.
    save_music(platformer / "music.wav")

    # Pong needs only two sounds.
    save_sound(pong / "bounce.wav", [(440, 440, 0.06)])
    save_sound(pong / "score.wav", [(392, 392, 0.1), (196, 196, 0.25)])


# Only run main() if this file was started directly, and not if another Python
# file has imported it.
if __name__ == "__main__":
    main()
