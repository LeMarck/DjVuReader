# Contributing to DjVu Reader

[README](README.en.md) · [Русский](CONTRIBUTING.md) · [Code of conduct](CODE_OF_CONDUCT.en.md)

You can report a bug, suggest an improvement, fix a translation or contribute code. We welcome issues and pull requests in English or Russian.

## Report a problem or suggest an idea

Report vulnerabilities [privately](SECURITY.md). Report [Code of Conduct](CODE_OF_CONDUCT.en.md) violations by email. Before submitting a bug report or suggestion, search [existing issues](https://github.com/LeMarck/DjVuReader/issues) first. If you find a match, add details in a comment.

- [Bug report](https://github.com/LeMarck/DjVuReader/issues/new?template=bug.yml). Include the app and OS versions, steps to reproduce, what you expected and what happened.
- [Feature request](https://github.com/LeMarck/DjVuReader/issues/new?template=feature.yml). Explain what you want to do and what gets in the way. Discuss major changes before starting work.
- [Accessibility issue](https://github.com/LeMarck/DjVuReader/issues/new?template=accessibility.yml). Describe where you encountered a barrier and which input methods or assistive technologies you used.

Issues and attachments are public. Remove personal data and file paths from screenshots and logs. Only attach DjVu samples you can share publicly.

If you don’t have a GitHub account, you can report a bug by email at [djvureader.app@gmail.com](mailto:djvureader.app@gmail.com). Include the app version, operating system and steps to reproduce the issue.

## Prepare your changes

1. Fork the repository on GitHub and create a branch from the latest `main`. Keep each pull request (PR) focused on one task.
2. For code changes, follow the [editor settings](.editorconfig) and the style of nearby files. Add or update tests. For a bug fix, check that the test reproduces the problem before applying the fix.
3. For interface changes, use the [UI Kit](docs/UI-KIT.en.md) components. English translations of app strings live in [src/localization.cpp](src/localization.cpp). Check both themes, English and Russian, narrow windows and keyboard navigation.
4. Follow the [build instructions for your OS](docs/BUILDING.en.md). Install the [testing tools](docs/TESTING.en.md) and stage new files with `git add`. Run these commands from the repository root.

   ```sh
   ctest --test-dir build --output-on-failure
   python3 tools/quality.py
   ```

For documentation-only changes, check links and Markdown rendering. If the document has a translation, review both versions.

## Submit a pull request

Open a PR against `main`. Explain why you made the change, link to any related issue and describe how to test it. Mention which OS you tested on and what remains untested. For interface changes, include screenshots in both themes.
