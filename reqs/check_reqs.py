#!/usr/bin/env python3
"""Check the project rules for the StrictDoc requirements in this directory.

StrictDoc itself checks the grammar and that every link resolves. This script
checks the rules StrictDoc does not know:

  * a document lives in <acronym>/<ACRONYM><number>.sdoc and the acronym is a
    MIL-STD-498 data item;
  * a requirement UID is the document acronym and a number, and is unique;
  * every requirement has a TITLE and one STATEMENT that uses SHALL;
  * a parent link names an existing requirement of a permitted document type;
  * an SRS requirement allocates an SSS requirement, an IRS requirement details
    an SSS or SRS requirement, an STD test case verifies an SRS or IRS
    requirement (a link inside one series is a succession link);
  * no SSS requirement is left without a child, and no current SRS or IRS
    requirement is left without an STD test case.

Usage: check_reqs.py [--tree] <requirements directory>
Exit status: 0 when every rule holds, 1 otherwise.
"""

import os
import re
import sys

TAXA = (
    "OCD SSS SSDD SRS IRS SDD IDD DBDD STP STD STR SDP SIP STRP SPS SVD SUM "
    "SCOM SIOM COM CPM FSM"
).split()

# Document types a requirement of each type may name as a parent, besides its
# own series (a succession link).
PARENTS = {
    "SSS": [],
    "SSDD": ["SSS"],
    "SRS": ["SSS"],
    "IRS": ["SSS", "SRS"],
    "SDD": ["SRS"],
    "IDD": ["IRS"],
    "DBDD": ["SRS"],
    "STP": ["SSS", "SRS", "IRS"],
    "STD": ["SRS", "IRS"],
    "STR": ["STD"],
}
# Types whose every requirement needs a parent in another document.
NEEDS_PARENT = ("SRS", "IRS", "SDD", "IDD", "STD")


def parse(path):
    """Return (title, [requirement dict]) for one .sdoc file."""
    with open(path, encoding="utf-8") as handle:
        text = handle.read()
    title = re.search(r"^\[DOCUMENT\]\n(?:.*\n)*?TITLE: (.*)$", text, re.M)
    reqs = []
    for block in re.split(r"^\[REQUIREMENT\]\n", text, flags=re.M)[1:]:
        block = re.split(r"^\[", block, flags=re.M)[0]
        uid = re.search(r"^UID: (.*)$", block, re.M)
        req_title = re.search(r"^TITLE: (.*)$", block, re.M)
        statement = re.search(r"^STATEMENT: >>>\n(.*?)\n<<<$", block, re.M | re.S)
        reqs.append(
            {
                "uid": uid.group(1) if uid else "",
                "title": req_title.group(1) if req_title else "",
                "statement": statement.group(1) if statement else "",
                "parents": re.findall(r"^- TYPE: Parent\n  VALUE: (.*)$", block, re.M),
            }
        )
    return (title.group(1) if title else ""), reqs


def series(uid):
    return re.sub(r"\d+$", "", uid)


def main(argv):
    tree = "--tree" in argv
    args = [arg for arg in argv[1:] if arg != "--tree"]
    if len(args) != 1:
        sys.stderr.write(__doc__)
        return 1
    root = args[0]
    errors = []
    docs = []
    by_uid = {}

    for dirpath, dirnames, filenames in sorted(os.walk(root)):
        dirnames.sort()
        for name in sorted(filenames):
            if not name.endswith(".sdoc"):
                continue
            path = os.path.join(dirpath, name)
            rel = os.path.relpath(path, root)
            match = re.fullmatch(r"([a-z]+)/([A-Z]+)(\d{3,})\.sdoc", rel)
            if not match or match.group(1).upper() != match.group(2):
                errors.append("%s: not <acronym>/<ACRONYM><number>.sdoc" % rel)
                continue
            acronym = match.group(2)
            if acronym not in TAXA:
                errors.append("%s: %s is not a MIL-STD-498 data item" % (rel, acronym))
            title, reqs = parse(path)
            docs.append((rel, acronym, title, reqs))
            for req in reqs:
                uid = req["uid"]
                if not re.fullmatch(re.escape(acronym) + r"\d{3,}", uid):
                    errors.append("%s: UID '%s' is not %s<number>" % (rel, uid, acronym))
                if uid in by_uid:
                    errors.append("%s: UID %s is defined twice" % (rel, uid))
                by_uid[uid] = req
                if not req["title"]:
                    errors.append("%s: %s has no TITLE" % (rel, uid))
                if "SHALL" not in req["statement"]:
                    errors.append("%s: %s has no SHALL statement" % (rel, uid))

    children = {}
    for rel, acronym, _, reqs in docs:
        for req in reqs:
            uid = req["uid"]
            foreign = 0
            for parent in req["parents"]:
                if parent not in by_uid:
                    errors.append("%s: %s names unknown parent %s" % (rel, uid, parent))
                    continue
                children.setdefault(parent, []).append(uid)
                if series(parent) == acronym:
                    continue
                foreign += 1
                if series(parent) not in PARENTS.get(acronym, []):
                    errors.append(
                        "%s: %s may not have a %s parent (%s)"
                        % (rel, uid, series(parent), parent)
                    )
            if acronym in NEEDS_PARENT and not foreign:
                errors.append("%s: %s has no parent in another document" % (rel, uid))

    for rel, acronym, _, reqs in docs:
        for req in reqs:
            uid = req["uid"]
            kinds = set(series(child) for child in children.get(uid, []))
            if acronym in kinds:
                continue  # replaced by a successor; the successor is checked
            if acronym == "SSS" and not kinds:
                errors.append("%s: %s has no child requirement" % (rel, uid))
            if acronym in ("SRS", "IRS") and "STD" not in kinds:
                errors.append("%s: %s has no STD test case" % (rel, uid))

    if tree:
        for rel, _, title, reqs in docs:
            print("%-20s %4d requirements  %s" % (rel, len(reqs), title))
        print("%-20s %4d requirements" % ("total", len(by_uid)))
    for error in errors:
        sys.stderr.write("check_reqs: %s\n" % error)
    if not tree:
        print(
            "check_reqs: %d documents, %d requirements, %d errors"
            % (len(docs), len(by_uid), len(errors))
        )
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
