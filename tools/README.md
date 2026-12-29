# Add a paper to the series

Use the next permanent numbered directory. Start with `paper-01/` and continue in numerical order, using at least two digits. A title change never changes the number. Cite an edition at a specific revision when sharing an earlier result.

## A paper folder

| Path | What the reader should find |
|---|---|
| `README.md` | The question, result, strongest limitation, authors, terms, citation and quick start |
| `paper/paper.pdf` | The paper, with editable sources, references, figures and build instructions in the same folder |
| `examples/README.md` and `index.html` | A small example and a browser entry point that works offline |
| `results/README.md` | A map from paper claims to saved observations, analysis code, checks and the costs of longer reproductions |
| `verify` and `check-examples` | Local POSIX shell entry points for saved evidence and the examples |
| `CITATION.cff`, licences and notices | The edition-specific metadata and attributions for distributed materials |

Choose natural subdirectories for each experiment. Keep a paper readable when copied alone. Use relative paths in local guides. Do not make a reader clone the research workspace, run the full study or fetch datasets to check saved arithmetic.

## Register the folder

1. Copy the reviewed files into a fresh directory at the repository root. Keep builds, source datasets, credentials, machine paths and personal scratch files outside it.
2. Append one tab-separated row to [tools/series.tsv](series.tsv) in numerical order. Use the directory name, title, one plain-text summary, and either `Draft` in a private working tree or `Published` for a released paper. Avoid markup, tabs and line breaks in the text. A preview containing a draft is private.
3. Run `sh tools/series render` from the repository root to generate [README.md](../README.md) and [index.html](../index.html). Keep the catalogue template in `catalogue.awk`. Run `sh verify` and `sh check-examples` on a clean copy. Run the same commands inside the new folder on its own. The root commands also accept a single folder name.
4. Check the manuscript build, HTML, all local paths and citations. Review source and licence scope for that paper. Preserve previous published folders, executable bits and attribution. Verify the final public file list contains no drafts.
5. Record the specific commit with the release. Publication and any external archive submission are separate decisions.

The live gallery uses the same layout as the repository. Link to a demo with its numbered folder in the address. Keep the project home as the permanent link for the series. Check each paper’s separate citation, notices, licence scope and archive metadata before updating the root metadata.
