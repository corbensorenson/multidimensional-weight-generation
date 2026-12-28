# Reporting a problem or a reproduction

Use one issue per report. Give it a short title that names the example or result. Start with the release version or commit and the file, demo or paper section you checked. Include your operating system and architecture, plus the browser or compiler version. Remove personal paths, credentials and private data from logs and screenshots.

**For a problem**, give the shortest steps that trigger it, what you expected and what you saw. For a browser issue, say whether you opened a local file or a hosted page.

**For a reproduction**, name the claim, commands, input versions and checksums, settings, seeds and hardware. Compare expected and observed values with units. Include failed attempts and any changes to the recipe. Keep datasets and model files out of the report.

From the project root, run the relevant check and include its last line or first error.

```sh
sh verify
sh check-examples
```

The first checks arithmetic in saved tables. The second builds native examples and checks the chess conversion. Neither repeats training or establishes accuracy. See the [reader guide](README.md) for requirements. The hosted workflow and Linux support (Ubuntu) remain untested.
