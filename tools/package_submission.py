#!/usr/bin/env python3
"""Assemble the course submission zip in the required folder layout.

Run from the repository root:

    python tools/package_submission.py

Output: Series_XX_Section_X_Group_XX_kacchiOS.zip at the repository root.

Replace the XX placeholders in ARCHIVE_NAME with your series, section and
group values before submitting.
"""
import os
import shutil
import tempfile
import zipfile

ARCHIVE_NAME = "Series_XX_Section_X_Group_XX_kacchiOS.zip"

SOURCE_SUFFIXES = (".c", ".h", ".S", ".ld")
DOCS = ("Checklist.pdf", "Project_Report.pdf", "Individual_Contribution.pdf")
VIDEO = "Demo_Video.mp4"


def main():
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    staging = tempfile.mkdtemp(prefix="kacchi-submission-")
    try:
        src = os.path.join(staging, "src")
        docs = os.path.join(staging, "docs")
        video = os.path.join(staging, "video")
        for directory in (src, docs, video):
            os.makedirs(directory)

        copied_sources = []
        for name in sorted(os.listdir(root)):
            path = os.path.join(root, name)
            if not os.path.isfile(path):
                continue
            if name == "Makefile" or name.endswith(SOURCE_SUFFIXES):
                shutil.copy2(path, os.path.join(src, name))
                copied_sources.append(name)

        for name in DOCS:
            source = os.path.join(root, "docs", name)
            if not os.path.isfile(source):
                raise SystemExit("missing document: " + source)
            shutil.copy2(source, os.path.join(docs, name))

        source = os.path.join(root, "video", VIDEO)
        if not os.path.isfile(source):
            raise SystemExit("missing video: " + source)
        shutil.copy2(source, os.path.join(video, VIDEO))

        shutil.copy2(os.path.join(root, "Readme.md"),
                     os.path.join(staging, "README.md"))

        archive = os.path.join(root, ARCHIVE_NAME)
        with zipfile.ZipFile(archive, "w", zipfile.ZIP_DEFLATED) as bundle:
            for folder in (src, docs, video):
                for base, _, files in os.walk(folder):
                    for name in files:
                        full = os.path.join(base, name)
                        arcname = os.path.join(
                            os.path.relpath(folder, staging),
                            os.path.relpath(full, folder),
                        )
                        bundle.write(full, arcname)
            bundle.write(os.path.join(staging, "README.md"), "README.md")

        print("created", archive)
        print("source files:", ", ".join(copied_sources))
        print("documents:", ", ".join(DOCS))
        print("video:", VIDEO)
    finally:
        shutil.rmtree(staging, ignore_errors=True)


if __name__ == "__main__":
    main()
