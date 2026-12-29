# The table supplies plain text, in publication order.
function html(t) { gsub(/&/,"\\&amp;",t);return t }
function m(t) {print t > md}
function w(t) {print t > web}
NR>1 {
  id[++n]=$1; title[n]=$2; summary[n]=$3; status[n]=$4
  if($4=="Draft") draft=1
}
END {
  m("# Multi Dimension Matrix")
  m("")
  m("A series by Corben Sorenson on how the arrangement of a neural network’s weights affects what it stores, how it learns and what it can compute on demand.")
  m("")
  if(draft) {m("> **Private preview.** Draft papers and their code are still under review.");m("")}
  m("## Papers")
  w("<!doctype html><html lang=\"en\"><head><meta charset=\"utf-8\">")
  w("<meta name=\"viewport\" content=\"width=device-width,initial-scale=1\">")
  w("<title>Multi Dimension Matrix · Corben Sorenson</title>")
  w("<style>*{box-sizing:border-box}html{color-scheme:light}body{font:1.12rem/1.55 Georgia,serif;margin:0 auto;max-width:62rem;padding:2rem clamp(1.1rem,5vw,4rem);color:#142f42;background:#fbfcf9}header{border-top:5px solid #08635d;padding:1.35rem 0}header p,article p{max-width:65ch}h1,h2{font-weight:500;line-height:1.12;letter-spacing:-.025em;margin:.6rem 0}h1{font-size:clamp(2.15rem,6.5vw,3.6rem)}h2{font-size:clamp(1.6rem,4vw,2.15rem)}small,nav,footer{font:600 .92rem/1.55 system-ui,sans-serif}small{letter-spacing:.1em;color:#08635d}article{border-top:1px solid #9bb7b6;padding:1.75rem 0}nav{display:flex;gap:.7rem 1.55rem;flex-wrap:wrap}a{color:#005e58;text-underline-offset:.22em}a:hover{color:#903c12}a:focus-visible{outline:3px solid #be682e;outline-offset:.25rem}aside{padding:.7rem 1rem;background:#ffedda;color:#73340b}footer{border-top:1px solid #9bb7b6;padding:1.2rem 0}</style></head><body>")
  if(draft) w("<aside><strong>Private preview</strong> · Drafts and supporting code are under review.</aside>")
  w("<header><small>CORBEN SORENSON &nbsp; / &nbsp; RESEARCH SERIES</small><h1>Multi Dimension Matrix</h1><p>How does the arrangement of a neural network’s weights affect what it stores, how it learns and what it can compute on demand?</p></header><main>")
  for(i=1;i<=n;i++) {
    f=id[i]; num=substr(f,7)+0
    m("")
    if(f=="paper-01") m("<a name=\"multidimensional-weight-generation\"></a>")
    m("### Paper "num" · ["title[i]"]("f"/README.md)" (status[i]=="Draft"?" · Draft":""))
    m("")
    m(summary[i])
    m("")
    m("[Read the PDF]("f"/paper/paper.pdf) · [Examples]("f"/examples/README.md) · [Results and checks]("f"/results/README.md) · [Code and guide]("f"/)")
    if(f=="paper-01") {
      m("")
      m("<a name=\"four-results\"></a><a name=\"use-it-in-your-own-model\"></a><a name=\"limits\"></a>")
      m("[Four results](paper-01/README.md#four-results) · [Use it in your own model](paper-01/README.md#use-it-in-your-own-model) · [Limits](paper-01/README.md#limits)")
    }
    w("<article id=\""f"\"><small>PAPER "substr(f,7)" &nbsp; / &nbsp; "toupper(status[i])"</small><h2>"html(title[i])"</h2><p>"html(summary[i])"</p><nav aria-label=\"Paper "num"\"><a href=\""f"/paper/paper.pdf\">Read PDF</a><a href=\""f"/index.html\">Explore examples</a>")
    if(status[i]=="Published") w("<a href=\"https://github.com/corbensorenson/multidimensional-weight-generation/tree/main/"f"\">Code and results</a>")
    else w("<a href=\""f"/README.md\">Draft guide</a>")
    w("</nav>")
    if(f=="paper-01") {
      w("<figure id=\"rook\" style=\"margin:1.5rem 0 .6rem\"><a href=\"paper-01/chess/rook.html\"><img alt=\"Explore a weight in Rook, the chess reader\" style=\"display:block;max-width:100%;height:auto\" src=\"paper-01/chess/demo.png\"></a></figure>")
      w("<nav aria-label=\"Paper 1 demos\"><a href=\"paper-01/chess/rook.html\">Explore Rook</a><a href=\"paper-01/digits/draw.html\">Draw a digit</a><a href=\"paper-01/examples/hypercube.html\">Follow a weight</a><a href=\"paper-01/examples/signed.html\">Trace the signs</a><a href=\"paper-01/examples/cache.html\">Set a memory limit</a></nav>")
    }
    w("</article>")
  }
  w("</main><footer>Open the examples offline from the extracted files, or visit the <a href=\"https://github.com/corbensorenson/multidimensional-weight-generation\">repository</a>.</footer></body></html>")
  m("")
  m("## Try it")
  m("")
  m("Open [the live gallery](https://corbensorenson.github.io/multidimensional-weight-generation/) or open `index.html` in an extracted copy to explore the papers offline.")
  m("")
  m("[![Rook recommends d2–d4. Inspect how the chess reader computes a weight.](paper-01/chess/demo.png)](https://corbensorenson.github.io/multidimensional-weight-generation/paper-01/chess/rook.html)")
  m("")
  m("[Explore Rook](https://corbensorenson.github.io/multidimensional-weight-generation/paper-01/chess/rook.html) · [Draw a digit](https://corbensorenson.github.io/multidimensional-weight-generation/paper-01/digits/draw.html) · [Explore the hypercube](https://corbensorenson.github.io/multidimensional-weight-generation/paper-01/examples/hypercube.html)")
  m("")
  m("## What can I reproduce?")
  m("")
  m("Run `sh verify` for the saved results or `sh check-examples` for the examples. To check one paper, use `sh verify paper-01` or run either command inside that paper’s folder. Each guide lists its dependencies, scope and reproduction costs. These commands run locally and do not train models.")
  m("")
  m("## Licences and citation")
  m("")
  m("See each paper’s README for citation and file-level terms. Paper 1 uses [Apache 2.0](LICENSE) for original code, [CC BY 4.0](LICENSE-CC-BY-4.0) for the manuscript, documentation, results and chess weights, and [CC BY-SA 4.0](LICENSE-CC-BY-SA-4.0) for fitted digit weights. [Third-party terms](paper-01/THIRD-PARTY-NOTICES.md) apply separately. Please consider citing the paper you use.")
  if (title[2] && id[2]=="paper-02" && status[2]=="Published") {
    m("")
    m("Paper 2 covers original code under [Apache 2.0](paper-02/LICENSE) and original text, figures and results under [CC BY 4.0](paper-02/LICENSE-CC-BY-4.0). See [credits](paper-02/CREDITS.md) and [third-party terms](paper-02/THIRD-PARTY-NOTICES.md).")
  }
  if(draft) {m("");m("Distribution terms for any private drafts are pending.")}
  m("")
  m("[Report a reproduction](CONTRIBUTING.md) · [Add a paper](tools/README.md)")
}
