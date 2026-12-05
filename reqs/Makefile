# StrictDoc requirements for the MPC5744P LLVM toolchain.
#
# Run from the repository root as "make -C reqs <target>", or from this
# directory as "make <target>". "make strictdoc-help" lists the targets.
#
# The .sdoc files under this directory are the source. HTML is generated
# into requirements_html/ at the repository root and is never edited by hand.

VENV      ?= /keg/cursor/venv_cursor
STRICTDOC := $(VENV)/bin/strictdoc
PYTHON    := $(VENV)/bin/python

REQS := $(abspath $(dir $(lastword $(MAKEFILE_LIST))))
ROOT := $(abspath $(REQS)/..)
OUT  := $(ROOT)/requirements_html
EXPORT_FORMATS ?= html,json,rst
PORT ?= 5111

EXPORT := cd $(ROOT) && $(STRICTDOC) export $(REQS) --config $(REQS)/strictdoc_config.py

.PHONY: strictdoc-help strictdoc-init strictdoc-validate strictdoc-generate \
        strictdoc-export strictdoc-serve strictdoc-tree clean

strictdoc-help:
	@echo "make strictdoc-init      create the virtual environment, install StrictDoc and the pre-commit hook"
	@echo "make strictdoc-validate  check UIDs, parent links, test coverage and document grammar"
	@echo "make strictdoc-generate  generate HTML into $(OUT)"
	@echo "make strictdoc-export    export $(EXPORT_FORMATS) into $(OUT)"
	@echo "make strictdoc-serve     start the StrictDoc web server on port $(PORT)"
	@echo "make strictdoc-tree      show the document tree with requirement counts"
	@echo "make clean               remove the generated output"
	@echo
	@echo "Variables: VENV=$(VENV) EXPORT_FORMATS=$(EXPORT_FORMATS) PORT=$(PORT)"

strictdoc-init:
	test -x $(STRICTDOC) || { python3 -m venv $(VENV) && $(VENV)/bin/pip install strictdoc; }
	hook="$$(git -C $(ROOT) rev-parse --git-path hooks/pre-commit)"; \
	case "$$hook" in /*) ;; *) hook="$(ROOT)/$$hook";; esac; \
	if [ -e "$$hook" ] && ! cmp -s $(REQS)/pre-commit "$$hook"; then \
	    echo "strictdoc-init: $$hook exists and differs; merge reqs/pre-commit into it by hand" >&2; exit 1; \
	fi; \
	install -m 755 $(REQS)/pre-commit "$$hook"

# StrictDoc has no separate validate command: an export parses every document
# and fails on a grammar error or an unresolved link. check_reqs.py adds the
# project rules (UID form, MIL-STD-498 parent links, orphans, test coverage).
strictdoc-validate:
	$(PYTHON) -I $(REQS)/check_reqs.py $(REQS)
	tmp="$$(mktemp -d)"; \
	$(EXPORT) --formats=json --output-dir "$$tmp" >"$$tmp/log" 2>&1; rc=$$?; \
	[ $$rc -eq 0 ] || cat "$$tmp/log"; \
	rm -r "$$tmp"; exit $$rc

strictdoc-generate:
	$(EXPORT) --formats=html --output-dir $(OUT)
	touch $(OUT)/.stamp

strictdoc-export:
	$(EXPORT) --formats=$(EXPORT_FORMATS) --output-dir $(OUT)
	touch $(OUT)/.stamp

strictdoc-serve:
	cd $(ROOT) && $(STRICTDOC) server $(REQS) --config $(REQS)/strictdoc_config.py \
	    --output-path $(OUT) --port $(PORT)

strictdoc-tree:
	@$(PYTHON) -I $(REQS)/check_reqs.py --tree $(REQS)

clean:
	rm -r $(ROOT)/requirements_html
