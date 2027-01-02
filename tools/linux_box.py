#!/usr/bin/env python3
"""Moves a plugin's build.yml from the machine ubuntu-22.04 into a box with Ubuntu 22.04 on ubuntu-latest
(.github/actions/linux-box says why).   linux_box.py REPO_DIR ...   (--ref NAME: another branch of swtd-common, for a trial)"""
import re, sys

REF = 'stable'
USES = 'swtdr34mz-afk/swtd-common/.github/actions/linux-box@'


def body(t, job):
    return re.search(r'(?ms)^  ' + re.escape(job) + r':.*?(?=^  [\w-]+:|\Z)', t)[0]


def box(t):
    # the matrix of the job "plan": the Linux entry gets its box (written in plain and in escaped quotes)
    t = re.sub(r'\{"os": ?"ubuntu-22\.04", ?"name": ?"Linux"\}', '{"os": "ubuntu-latest", "name": "Linux", "box": "ubuntu:22.04"}', t)
    t = re.sub(r'\{\\"os\\": ?\\"ubuntu-22\.04\\", ?\\"name\\": ?\\"Linux\\"\}',
               r'{\\"os\\": \\"ubuntu-latest\\", \\"name\\": \\"Linux\\", \\"box\\": \\"ubuntu:22.04\\"}', t)
    out, job, box_due = [], None, None
    for l in t.split('\n'):
        m = re.match(r'  ([\w-]+):\s*(#.*)?$', l)
        if m: job, box_due = m[1], None
        if re.match(r'    runs-on: ubuntu-22\.04\s*$', l):
            if re.search(r'setup-node|emsdk', body(t, job)):        # (a browser or a toolchain of its own, nothing of it goes to users: on the machine)
                out.append('    runs-on: ubuntu-latest'); continue
            out += ['    runs-on: ubuntu-latest', '    container: ubuntu:22.04']; box_due = 'always'; continue
        if re.match(r'    runs-on: \$\{\{ matrix\.os \}\}\s*$', l) and '"box"' in t.replace('\\', ''):
            out += [l, '    container: ${{ matrix.box }}      # (Linux alone has one)']; box_due = 'linux'; continue
        out.append(l)
        if box_due and re.match(r'    steps:\s*$', l):
            out.append(f'      - uses: {USES}{REF}')
            if box_due == 'linux': out.append("        if: runner.os == 'Linux'")
            box_due = None
    return '\n'.join(out)


if __name__ == '__main__':
    a = sys.argv[1:]
    if a[:1] == ['--ref']: REF, a = a[1], a[2:]
    for d in a:
        p = d.rstrip('/') + '/.github/workflows/build.yml'
        o = open(p).read()
        if USES in o: print(d, 'has it'); continue
        n = box(o)
        left = len(re.findall(r'ubuntu-22\.04', n))
        open(p, 'w').write(n)
        print(d, 'boxes:', n.count(USES), 'left:', left)
