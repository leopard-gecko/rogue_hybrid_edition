#!/usr/bin/env python3
"""Generate roguehe.rb from the EXACT source archive produced by this run.

The numbered GitHub Release is separate from Rogue Hybrid Edition's in-game
version 108. Keep the Homebrew revision monotonic while that version stays 108.
"""
import argparse
import hashlib
from pathlib import Path
import re

REPO = 'leopard-gecko/rogue_hybrid_edition'
GAME_VERSION = '108'
TEMPLATE = Path(__file__).resolve().parent.parent / 'homebrew/templates/roguehe.rb.in'


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--tag', required=True, help='release tag, e.g. v003')
    parser.add_argument('--source', type=Path, required=True,
                        help='exact release source tar.gz from this Actions run')
    parser.add_argument('--output-dir', type=Path, required=True)
    args = parser.parse_args()

    if not re.fullmatch(r'v[0-9]{3}', args.tag, flags=re.ASCII) or args.tag == 'v000':
        parser.error('tag must be v followed by exactly three digits, from v001')
    number = int(args.tag[1:])
    expected = f'rogue_hybrid_edition-{args.tag[1:]}.tar.gz'
    if args.source.name != expected:
        parser.error(f'source must be named {expected}')
    if not args.source.is_file() or args.source.stat().st_size == 0:
        parser.error('source archive is missing or empty')

    digest = hashlib.sha256(args.source.read_bytes()).hexdigest()
    url = f'https://github.com/{REPO}/releases/download/{args.tag}/{expected}'
    # v001 was the initial 108 Formula, v002 used revision 1, etc.
    revision = f'  revision {number - 1}\n' if number > 1 else ''
    template = TEMPLATE.read_text(encoding='utf-8')
    values = {
        '@SOURCE_URL@': url,
        '@VERSION@': GAME_VERSION,
        '@REVISION_LINE@': revision,
        '@SHA256@': digest,
    }
    for key, value in values.items():
        if template.count(key) != 1:
            raise ValueError(f'{TEMPLATE}: expected one {key}')
        template = template.replace(key, value)
    if re.search(r'@[A-Z_]+@', template):
        raise ValueError('unresolved Formula template placeholder')

    args.output_dir.mkdir(parents=True, exist_ok=True)
    output = args.output_dir / 'roguehe.rb'
    output.write_text(template, encoding='utf-8')
    print(f'Generated {output}')
    print(f'Source SHA-256: {digest}')
    print(f'Release URL: {url}')
    print('Publish the draft Release before updating homebrew-game.')


if __name__ == '__main__':
    main()
