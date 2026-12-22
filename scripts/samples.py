"""The example programs of the browser editors, web/samples.txt, in one language.

«en|ko|ja|zh|ru» holds a text in every language. A line "? text" at the start is an answer for `ask`.
"""
import re
from pathlib import Path

LANGUAGES = ["en", "ko", "ja", "zh", "ru"]


def load(language):
    def pick(match):
        texts = match[1].split("|")
        assert len(texts) == len(LANGUAGES), match[0]
        return texts[LANGUAGES.index(language)]
    samples = {}
    for part in (Path(__file__).parent.parent / "web/samples.txt").read_text().split("=== ")[1:]:
        name, _, code = re.sub("«([^»]*)»", pick, part).partition("\n")
        answers = []
        while code.startswith("? "):
            line, _, code = code.partition("\n")
            answers.append(line[2:])
        samples[name + ".cai"] = (code.rstrip("\n"), answers)
    return samples


def words():
    """web/words.txt as {language: {key: text}}"""
    table = {l: {} for l in LANGUAGES}
    for row in (Path(__file__).parent.parent / "web/words.txt").read_text().splitlines():
        key, *texts = row.split("|")
        assert len(texts) == len(LANGUAGES) and all(texts), row
        for l, text in zip(LANGUAGES, texts):
            table[l][key] = text
    return table
