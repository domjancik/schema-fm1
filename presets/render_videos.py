"""Regenerate landing-page MP4s from the current WASM and the factory preset list."""
import subprocess
import tempfile
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont
from build_set import sounds

OUT = Path("outputs")
BATCHES = [(4, 13), (14, 21)]


def run(*args):
    subprocess.run(args, check=True)


def type_at(size):
    for family in ("DejaVuSans.ttf", "segoeui.ttf", "Arial.ttf"):
        try:
            return ImageFont.truetype(family, size)
        except OSError:
            continue
    raise RuntimeError("Install DejaVu Sans, Segoe UI or Arial to render preset titles.")


def title_card(slot, first, last):
    name, role, control, _, _ = sounds[slot - 4]
    image = Image.new("RGB", (896, 512), "#0d1720")
    draw = ImageDraw.Draw(image)
    draw.rectangle((15, 15, 496, 496), outline="#42625d")
    x = 523
    draw.text((x, 60), "Schéma Sound-1", font=type_at(24), fill="#9adcc5")
    draw.text((x, 150), f"PRESET  {slot:02}", font=type_at(19), fill="#a5acc8")
    draw.text((x, 189), name, font=type_at(38), fill="#f2f6f2")
    draw.text((x, 247), role, font=type_at(23), fill="#bdd2d4")
    draw.text((x, 333), "MACRO 1", font=type_at(16), fill="#a5acc8")
    draw.text((x, 362), control, font=type_at(24), fill="#98e8cb")
    for i in range(first, last + 1):
        left = x + (i - first) * 30
        draw.rectangle((left, 447, left + 23, 451), fill="#98e8cb" if i == slot else "#384954")
    return image


def batch(first, last, tmp):
    clips = []
    stem = f"preset-batch-{first}-{last}"
    with (tmp / "audio.pcm").open("wb") as soundtrack:
        for slot in range(first, last + 1):
            run("node", "presets/capture_lcd.js", str(slot), tmp/"lcd.raw", tmp/"sound.raw")
            soundtrack.write((tmp/"sound.raw").read_bytes())
            title_card(slot, first, last).save(tmp/"card.png")
            clip = tmp/f"slot-{slot}.mp4"
            run("ffmpeg", "-loglevel", "error", "-y", "-f", "rawvideo", "-pixel_format", "rgb565be",
                "-video_size", "240x240", "-framerate", "25", "-i", tmp/"lcd.raw", "-i", tmp/"card.png",
                "-filter_complex", "[0:v]scale=480:480:flags=neighbor[lcd];[1:v][lcd]overlay=16:16",
                "-frames:v", "100", "-c:v", "libx264", "-pix_fmt", "yuv420p", "-crf", "17", clip)
            clips.append(f"file '{clip.name}'")
    playlist = tmp/"clips.txt"
    playlist.write_text("\n".join(clips), encoding="utf8")
    movie = tmp/f"{stem}.mp4"
    run("ffmpeg", "-loglevel", "error", "-y", "-f", "concat", "-safe", "0", "-i", playlist,
        "-f", "s16le", "-ar", "44100", "-ac", "1", "-i", tmp/"audio.pcm", "-c:v", "copy",
        "-c:a", "aac", "-b:a", "128k", "-movflags", "+faststart", movie)
    run("ffmpeg", "-loglevel", "error", "-y", "-ss", "0.8", "-i", movie, "-frames:v", "1", OUT/f"{stem}.png")
    movie.replace(OUT/movie.name)


if __name__ == "__main__":
    with tempfile.TemporaryDirectory(dir="work") as directory:
        for first, last in BATCHES:
            batch(first, last, Path(directory))
