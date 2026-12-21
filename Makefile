PYTHON ?= python3
VSCE ?= vsce

.PHONY: all cli test check-guide guide web extension test-editor
all: cli

cli:
	$(PYTHON) scripts/build.py

test: cli
	$(PYTHON) -B -m unittest discover -s tests -p 'test_*.py'
	./caiman test examples

guide:
	$(PYTHON) scripts/guide.py

check-guide: cli
	$(PYTHON) -B scripts/check-guide.py

web:
	$(PYTHON) scripts/web.py

extension: cli
	VSCE="$(VSCE)" ./scripts/package-extension.sh

test-editor: extension
	./scripts/test-editor.sh
