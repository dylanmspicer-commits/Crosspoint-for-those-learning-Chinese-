# Dictionary

Look up words and phrases while reading an EPUB using an offline StarDict dictionary stored on the SD card.

## Supported Format

The reader supports **StarDict** dictionaries. When searching for dictionaries online, look for "StarDict format" or files with `.dict`, `.idx`, and `.ifo` extensions.

A dictionary folder must contain:

- `.idx` — word index (required, **must be uncompressed** — a `.idx.gz` will not work; decompress it on your computer with `gzip -d` first)
- `.dict` or `.dict.dz` — definition data (`.dict.dz` is supported as-is; entries are decompressed on the fly during lookup)
- `.syn` — synonym index (optional; maps alternate spellings and irregular forms to their headword)
- `.ifo` — metadata (optional)

Not supported: dictionaries with 64-bit index offsets (`idxoffsetbits=64` in the `.ifo` — rare, and rejected with an error).

> [!NOTE]  
> If you use .dict.dz and Crosspoint failed to load your dictionary with error message "Not enough memory", try unzipping it.

## Setting Up a Dictionary

1. Copy your dictionary folder(s) to `/dictionaries/` on the SD card — one dictionary per folder, e.g. `/dictionaries/webster/webster.idx` + `webster.dict.dz`. A hidden `/.dictionaries/` folder (dot-prefixed) works the same way, for keeping it out of the file browser.
2. Open **Settings → Reader → Dictionary** on the device.
3. Select a dictionary from the list, **All dictionaries** to search every installed one, or **None** to disable lookups.

With **All dictionaries**, a lookup shows the entry from every dictionary that has the word. Each dictionary's entry starts on a new page under its name, so page forward to move from one dictionary to the next. A Chinese–English and an English dictionary can be installed side by side, and a dictionary added later is used without changing the setting. Up to eight dictionaries are searched. If the combined entries pass the definition size limit, the later dictionaries are left out.

When the entries use different formats (some HTML, some plain text), all of them are shown as plain text.

### Dictionary Order

**Settings → Reader → Dictionary Order** (shown when two or more dictionaries are installed) sets the order dictionaries are searched and shown in. Select a dictionary to pick it up, then select the row to move it to; **Back** puts a picked-up dictionary down again. Dictionaries added later appear at the end, in name order. A number prefix on a folder name, such as `1-cedict`, is hidden in the list and in definition headings.

The Dictionary setting only appears when at least one usable dictionary folder exists. Folders containing more than one dictionary (multiple `.idx` stems) are skipped as ambiguous.

## Looking Up Words and Phrases

Two ways to start a lookup while reading:

- Open the reader menu (**Confirm**) and choose **Look Up**.
- Or set **Settings → Controls → Long-press Menu** to "Dictionary", then hold **Confirm** (~0.4s) on the reading page.

### Selecting Text

**On button-driven devices:**

1. A selection cursor appears on a word. Use **Left/Right** to navigate between words in reading order, and the side **Up/Down** buttons to jump between lines or flip across nearby pages.
2. Press **Confirm** (**Select**) to anchor the start of the selection.
3. **Single word:** Press **Confirm** again immediately (**Look Up**) to look up the highlighted word.
4. **Phrase / multiple words:** Use **Left/Right** or **Up/Down** to extend the highlighted selection across words, lines, or pages. Then press **Confirm** (**Look Up**).
5. Press **Back** at any time to cancel and return to reading.

**On touchscreen devices:**

- Press and hold a word. The whole word is selected, with a handle at each end and **Highlight**, **Add Note** and **Look Up** in a floating toolbar. Drag either handle to change the selection, then tap an action.
- On a saved highlight, you can use **Look Up** as usual. **Delete** replaces **Highlight** and asks for confirmation before removing the entire clipping. Adjusting the selected range brings back **Highlight**.
- Chinese text has no spaces between words, so the reader checks your dictionaries for the longest word (up to six characters) that contains the held character, and selects it. This works when a word continues onto the next line or page. If the selection is too short, for example two characters of a four-character idiom, drag a handle to extend it. Detection needs the dictionary's index, which the first **Look Up** builds; until then a single character is selected.
- An English word hyphenated at the end of a line is selected as one word.
- The floating box shows up to three lines from the first matching dictionary in a small font, even if you use large text for reading. It keeps pinyin and meanings together, for example `túshūguǎn · library`. Tap **Look Up** for the full entry. If the dictionary needs indexing or has no match, you see just the buttons.
- The box moves below the selection when there is too little room above it. Drag either handle to hide the box and release to see the updated preview. For a long passage the toolbar can sit between the handles or show only the buttons.
- **Look Up** and **Save Word** use only the Chinese characters of a selection, never punctuation next to them, and the shading and handles stop at the character.

On the very first lookup with a dictionary (and again whenever the `.idx` or `.syn` source file changes), the reader shows *"Indexing dictionary…"* while it builds small sidecar files next to them — a `.qidx` for the word index, and a `.sidx` when a `.syn` synonym file is present. Each sidecar is rebuilt independently, only when its own source changes. This takes a few seconds for large dictionaries and makes all subsequent lookups fast. The sidecars can be deleted safely at any time — they will simply be rebuilt.

### How Lookup Works

1. **Direct match** — the word or phrase is searched as-is (case-insensitive) in the dictionary index. Leading and trailing punctuation and whitespace are stripped automatically. Multi-word phrases match dictionary entries containing spaces (such as idioms, phrasal verbs, or compound terms). An index may list the same headword more than once (one entry per part of speech, for example); every entry it lists is shown, each labelled with its headword.
2. **Synonyms** — on a miss, if the dictionary ships a `.syn` file, alternate spellings and irregular forms recorded there are resolved to their headword (e.g. `oxen` → `ox`, `colour` → `color`). All the headwords a synonym points at are shown. This step is skipped if the `.sidx` sidecar could not be built (e.g. transient low memory during indexing); the dictionary otherwise stays usable, and the build is retried the next time it is opened.
3. **Stemming** — still no match: common English word forms are retried automatically: possessives and plurals (`dogs` → `dog`, `stories` → `story`) and verb endings (`walked` → `walk`, `running` → `run`, `making` → `make`).
4. **Not found** — a short popup appears and you return to word selection.

## The Definition Screen

When a word is found, the definition screen shows the matched headword at the top and the definition text below, with a page counter for long definitions. A word that maps to several definitions shows all of them one after another, each labelled with its headword; if they do not all fit, the ones that fit are shown. If the first definition fills the size limit, it is shown alone without an extra label.

HTML dictionaries (`sametypesequence=h`) and XDXF dictionaries (`sametypesequence=x`) use the EPUB text-layout engine for supported formatting such as headings, bold, italics, lists, and line breaks. Unrecognized tags keep their text without special formatting. Images and CSS styling are ignored. Definitions that are too large or cannot be parsed or laid out within the available memory fall back to plain text.

Definitions are drawn in your reading font. Dictionaries may use IPA symbols (e.g. `ˈ ː ɹ ɪ ʊ`…) as pronunciation guide, which built-in reader fonts do not include, so they are shown as `�`. To see them, install an [SD card font](./sd-card-fonts.md) that covers IPA and select it as the reading font.

- **Left/Right** or side **Up/Down** — previous / next page
- **Confirm** — select words or a phrase inside the definition, then choose **Look Up**
- **Long press on text** — select the touched word on touchscreen devices when touch reader controls are enabled
- **Back during selection** — cancel selection
- **Back while reading a definition** — return to the previous definition, or to book word selection at the first definition. If you started the lookup by pressing and holding text in the book, you return to reading instead
- **Long Back while reading a definition** — hold **Back** for at least one second, then release to close all definitions and return directly to reading
- **Long press the header Back arrow** — close all definitions and return directly to reading on touchscreen devices, even when touch reader controls are disabled

During definition word selection, press **Back** to cancel selection first, then hold **Back** or long-press the header Back arrow to leave the lookup chain.

Nested lookups use the same dictionary. Both formatted and plain-text definitions support selection.
Returning to a previous definition restores its page and remembers its selection for the next press of **Confirm**.

The reader keeps up to 16 previous definitions. At this limit, another lookup shows a brief message and leaves the current definition open.
A failed lookup reloads the current definition and keeps its page and selection.

The current definition is released before loading another entry, so two definitions do not need to fit in memory together.
Returning to a previous definition reads it from the SD card again.
If a previous definition cannot be read or its position restored, the definition screen closes and returns to book word selection.
The screen also closes if a failed forward lookup cannot reload the current definition.


## Where to find dictionaries

> credit to https://github.com/koreader/koreader/wiki/Dictionary-support for the list.

- The [reader.dict](https://www.reader-dict.com) (ex "BoboTiG/ebook-reader-dict") project provides StarDict version of daily dumps of [Wiktionary](https://www.wiktionary.org/) monolingual dictionaries for a variety of languages. It also provides [non-free multilingual](https://www.reader-dict.com) dictionaries.
- The [WikDict](https://www.wikdict.com) project provides free bilingual dictionaries based on [Wiktionary](https://www.wiktionary.org/) for a lot of language pairs. StarDict versions can be [downloaded from here](https://download.wikdict.com/dictionaries/stardict/).
- The [`Vuizur/Wiktionary-Dictionaries`](https://github.com/Vuizur/Wiktionary-Dictionaries) repository contains dictionaries based on [Wiktionary](https://www.wiktionary.org/) from many languages to English, including English-English.
- The [DictInfo](https://www.dictinfo.com/) website provides outdated monolingual dictionaries based on [Wiktionary](https://www.wiktionary.org/).
- The [Firedict site](https://tuxor1337.frama.io/firedict/dictionaries.html) contains a list of freely available dictionaries.
- [wiktionary_stardict](https://xxyzz.github.io/wiktionary_stardict/): update monthly.
- [Fictionaries](https://fictionary.gumroad.com/) provides dictionaries for various speculative fiction books and series.
- [World Factbooks Archive](https://github.com/MilkMp/CIA-World-Factbooks-Archive-1990-2025) provides 36 years of CIA's World Factbook dictionaries in StarDict format.
- [StarDict-Hebrew](https://github.com/Uri-Tauber/StarDict-Hebrew) Hebrew-English StarDict versions of Babylon dictionaries.

## Vocabulary List

Each book has its own list of Chinese words you want to remember.

- **Save a word:** press and hold a Chinese word in the book, then tap **Save Word** (shown when the selection is a few Chinese characters). Or tap **Save Word** at the bottom of a Chinese word's definition page; it shows **Saved** once the word is in the list. Both ways save the position in the book and, when memory allows, the surrounding sentence. Long sentences are shortened to about 60 characters, with "…" where text was cut.
- **See the list:** open the reader menu and choose **Vocabulary** (shown once the book has a saved word). Each word appears with a one-line note taken from your dictionaries, such as its pinyin and first meaning.
- **Tap a word** to see the sentence it came from, with **Definition** (its full entry) and **Go to Passage** (back to that place in the book). Words saved before sentences were kept show their note instead, without **Go to Passage**. **Hold a word** (or hold **Confirm**) to delete it.
- **Underlines:** saved words get a dotted underline wherever they appear in the book, also when a word runs onto the next line. Turn this off in **Settings → Reader → Underline Saved Words**.

A word is saved once per book. The list is stored with the book's highlights and moves or is deleted along with the book. Up to 2000 words per book on the X4 Pro and other ESP32-S3 devices, 500 on the X3 and X4.

If your vocabulary list disappears after an interrupted deletion, reopen the book so the reader can try to restore the list from its backup.

## X4 Pro reading history preview

The experimental `x4pro-cichuang` build supports local reading history for the 词窗 Mac dictionary.
Other builds keep their existing behavior. Pairing, battery use and timing still need tests on a physical X4 Pro.

1. Back up the SD card. Build with `pio run -e x4pro-cichuang` and install that build on your X4 Pro.
2. In 词窗 open Sync reader → First-time setup → Create pairing file. Save the six-digit code.
   Copy `cichuang.txt` to the SD card root with a card reader. Keep it private.
   Use the generated six digits, optionally followed by a newline. The reader rejects 123456.
3. Turn off Bluetooth Page Turner and restart. Leave Home or an EPUB visible. Wi-Fi and USB Drive must be off.
   On the Mac choose Sync via Bluetooth. Enter the code when macOS asks.
   The reader advertises for 45 seconds at a time. It makes at most three attempts
   within two minutes of the first attempt after boot. Wake it again to transfer later entries.
   An interrupted transfer resumes from the last complete checkpoint on the Mac.
   A remembered Mac can reconnect while the app runs. Only use trusted local networks for Wi-Fi transfer.
4. To stop logging, remove the configuration file and restart. Forget the Bluetooth connection
   on the Mac separately. Disable File Transfer when finished. Anyone with SD card access can read the files.

The log includes book titles and the surrounding sentence when available.
Matching Chinese definition previews stay in history after 450 ms. An explicit Look Up
can also create a record when the full definition opens. Nested dictionary lookups are excluded.
Highlight excerpts contain at most 200 UTF-8 bytes. Use Wi-Fi for full saved highlights
and older saved words. Bluetooth transfers the reading log only. Page timing includes pauses
and overlays. Pages with ideographs count from three seconds. Time is capped at five minutes per page.
Character counts estimate the number of ideographs shown.
Turn the page or leave the book to record time. A session groups events from one boot.

The reader appends plaintext records to `/.crosspoint/clippings/reading.tsv`, even when the
page turner prevents Bluetooth transfers. The log stops at 8 MiB. Removing a word, highlight
or book leaves this history intact. To clear it, back it up and remove that file with the reader off,
then disconnect Bluetooth in the dictionary to reset its import position. Previously imported
records stay on the Mac. Treat the log, configuration file and exported backups as private.
