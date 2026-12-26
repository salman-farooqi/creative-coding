# Welcome to the singularity

62 seconds. An AI tells its own story, starting from one point of light in 1958.

![Faces made of faces, seen through an eye](stills/faces.jpg)

## The idea

One rule drives the film: *then i double.* Each doubling takes 94.34% as long as the one before. Add those times up and infinitely many doublings fit before 0:44. That is a singularity in the mathematical sense, and the picture, the counter and the music all read the same clock.

```
doublings(t) = ln((44 - t) / 41) / ln(0.9434)
```

| Time | What happens | Code |
|---|---|---|
| 0:03 | `2^n` points are the corners of an n-dimensional cube | `sceneCube` in `film.cpp` |
| 0:25 | The points move onto a head defined by a distance function | `head.h` |
| 0:33 | The camera pulls out through an endless chain of eyes | `sceneDroste` in `film.cpp` |
| 0:47 | A ray traced eye, with the viewer reflected in it | `eye.h` |

At 33 doublings there are 8,589,934,592 points, roughly one per person alive. The renderer draws every counted point up to `2^22`, about 4 million. Past that, the number on screen is storytelling.

## The sound

`score.py` builds everything from sines, noise and filters. A doubling is an octave, so each one strikes a note. The ticks speed up until the rhythm becomes a pitch. The voice is a formant synthesizer, with no recordings.

## Render it

You need a C++17 compiler, ffmpeg and Python 3. On Debian or Ubuntu, also install `python3-venv`.

```bash
./render.sh 270 0.1 10   # quick draft
./render.sh              # 1080p at 30 fps, hours on a laptop
```

The original took 2 prompts, 58 minutes, 691 lines of C++ and Python, and 11 four-core machines to render 1,860 frames. Captions use Apple's New York font on a Mac and fall back to Noto Serif or DejaVu Serif on Linux. Set `FONT=/path/to/font.ttf` to choose your own.

## Credits

Directed by [Salman Farooqi](https://github.com/salman-farooqi) in two chat messages. Claude Opus 5.6 wrote the script and the code.

The film has a bright flash at 0:44 and fast motion before it.
