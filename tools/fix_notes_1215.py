# moves the 15.12. collective notes that landed in the CHANGES.md intro under the "## Unreleased" heading
import re,sys,pathlib
p=pathlib.Path(sys.argv[1])/"CHANGES.md"; t=p.read_text()
u=re.search(r"^## Unreleased[^\n]*\n",t,re.M)
mine=[l for l in t[:u.start()].splitlines() if l.startswith("- ") and "<!-- no-announce -->" in l]
if not mine: print("ok"); sys.exit()
for l in mine: t=t.replace(l+"\n","",1)
u=re.search(r"^## Unreleased[^\n]*\n",t,re.M)
t=t[:u.end()]+"\n".join(mine)+"\n"+t[u.end():]; p.write_text(t); print("moved",len(mine))
