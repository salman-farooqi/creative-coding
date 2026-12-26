# Creative coding

Films and visuals made of code. No video generators, no stock footage, no 3D software, no audio samples. Each folder holds the full source and a script that renders the film.

| # | Film | Length | Made with |
|---|---|---|---|
| 001 | [Welcome to the singularity](films/001-welcome-to-the-singularity) | 1:02 | C++, Python, Claude Opus 5.6 |

[![Welcome to the singularity](films/001-welcome-to-the-singularity/stills/eye.jpg)](films/001-welcome-to-the-singularity)

Finished videos are attached to [releases](../../releases), because GitHub rejects files over 100 MB in a repo.

## Adding a film

1. Create `films/NNN-name/` with `src/`, `render.sh`, `README.md` and a few stills.
2. Keep each film self-contained. Copy what you need from an older film instead of sharing a library, so old films still render years later.
3. Add a row to the table above.
4. Tag it `NNN-name` and attach the finished video to that release.
