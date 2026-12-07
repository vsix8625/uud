#!/usr/bin/env python3

# usage: python tools/gen-api.py
#
# python tools/gen-api.py \
#    --include include \
#    --output docs/API.md \
#    --version-file VERSION \
#    --name UUD
#

import argparse
import re
from pathlib import Path


PLATFORMS = {
    "linux": "Linux",
    "win32": "Windows",
    "windows": "Windows",
    "macos": "macOS",
    "darwin": "macOS",
    "posix": "POSIX",
    "bsd": "BSD",
    "freebsd": "FreeBSD",
}


def mask_comments(source):
    """Replace comments with spaces, preserving offsets and newlines."""
    result = list(source)
    i = 0

    while i < len(source):
        if source.startswith("//", i):
            j = source.find("\n", i)
            if j == -1:
                j = len(source)

            for k in range(i, j):
                result[k] = " "

            i = j

        elif source.startswith("/*", i):
            j = source.find("*/", i + 2)
            j = len(source) if j == -1 else j + 2

            for k in range(i, j):
                if result[k] != "\n":
                    result[k] = " "

            i = j

        else:
            i += 1

    return "".join(result)


def mask_preprocessor(source):
    """Mask preprocessor directives, including continued lines."""
    lines = source.splitlines(keepends=True)
    result = []
    continuation = False

    for line in lines:
        if continuation or re.match(r"\s*#", line):
            result.append("".join(
                "\n" if c == "\n" else " " for c in line
            ))
            continuation = line.rstrip("\r\n").endswith("\\")
        else:
            result.append(line)

    return "".join(result)


def statement_end(source, start):
    """Find the semicolon ending a declaration."""
    braces = 0

    for i in range(start, len(source)):
        char = source[i]

        if char == "{":
            braces += 1
        elif char == "}":
            braces -= 1
        elif char == ";" and braces == 0:
            return i + 1

    return None


def extract_declarations(source, pattern):
    """Extract declarations matching a starting-token pattern."""
    masked = mask_preprocessor(mask_comments(source))
    declarations = []

    for match in re.finditer(pattern, masked):
        start = match.start()
        end = statement_end(masked, start)

        if end is None:
            continue

        declaration = source[start:end].strip()

        if declaration:
            declarations.append(declaration)

    return declarations


def classify_header(header):
    """Return platform group, or None for common public headers."""
    for part in header.parts:
        platform = PLATFORMS.get(part.lower())

        if platform:
            return platform

    return None


def collect_headers(include_dir):
    common = {}
    platforms = {}

    for header in sorted(include_dir.rglob("*.h")):
        relative = header.relative_to(include_dir)
        source = header.read_text(encoding="utf-8")

        types = extract_declarations(source, r"\btypedef\b")
        functions = extract_declarations(source, r"\bUUD_API\b")

        if not types and not functions:
            continue

        entry = {
            "types": types,
            "functions": functions,
        }

        platform = classify_header(relative)

        if platform:
            platforms.setdefault(platform, {})[relative] = entry
        else:
            common[relative] = entry

    return common, platforms


def code_block(declarations):
    if not declarations:
        return ""

    return "```c\n" + "\n\n".join(declarations) + "\n```\n\n"


def render_section(headers, section):
    """Render one global section across all headers."""
    output = []

    for header, entry in sorted(headers.items()):
        declarations = entry[section]

        if not declarations:
            continue

        output.append(f"### `{header.as_posix()}`\n\n")
        output.append(code_block(declarations))

    return "".join(output)


def render_api(headers, title):
    output = [f"## {title}\n\n"]

    output.append("### Types\n\n")
    output.append(render_section(headers, "types"))

    output.append("### Functions\n\n")
    output.append(render_section(headers, "functions"))

    return "".join(output)


def generate_markdown(include_dir, project_name, version):
    common, platforms = collect_headers(include_dir)

    output = [
        f"# {project_name} API Reference\n\n",
        f"**Version:** {version}\n\n",
        "> Automatically generated from public headers.\n\n",
    ]

    output.append(render_api(common, "Public API"))

    if platforms:
        output.append("## Platform-specific API\n\n")

        for platform, headers in sorted(platforms.items()):
            output.append(f"### {platform}\n\n")
            output.append(render_api(headers, f"{platform} API"))

    output.append("## Header Index\n\n")

    for header in sorted(include_dir.rglob("*.h")):
        relative = header.relative_to(include_dir)
        platform = classify_header(relative)
        group = f" ({platform})" if platform else ""

        output.append(f"- `{relative.as_posix()}`{group}\n")

    return "".join(output)


def main():
    parser = argparse.ArgumentParser(
        description="Generate Markdown API documentation from C headers."
    )

    parser.add_argument(
        "--include",
        type=Path,
        default=Path("include"),
        help="Public include directory (default: include)",
    )

    parser.add_argument(
        "--output",
        type=Path,
        default=Path("API.md"),
        help="Output Markdown file (default: API.md)",
    )

    parser.add_argument(
        "--version-file",
        type=Path,
        default=Path("VERSION"),
        help="Version file (default: VERSION)",
    )

    parser.add_argument(
        "--name",
        default="UUD",
        help="Project name (default: UUD)",
    )

    args = parser.parse_args()

    if not args.include.is_dir():
        parser.error(f"Include directory not found: {args.include}")

    if not args.version_file.is_file():
        parser.error(f"Version file not found: {args.version_file}")

    version = args.version_file.read_text(encoding="utf-8").strip()

    if not version:
        parser.error("Version file is empty")

    markdown = generate_markdown(
        args.include,
        args.name,
        version,
    )

    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(markdown, encoding="utf-8")

    print(f"Generated {args.output} (UUD {version})")


if __name__ == "__main__":
    main()
