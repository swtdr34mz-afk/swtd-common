#!/bin/bash
# The card check's own test: the template is good, and every kind of mistake is noticed (tools/card.cmake)
cd "$(dirname "$0")/.." || exit 1
t=$(mktemp -d); bad=0
try() {   # good|wrong, what, sed on the template, the word the message has to have
    sed "$3" card/swtd-card.json > "$t/c.json"
    if msg=$(cmake -DCARD="$t/c.json" -DPLUGIN="MY PLUGIN" -P tools/card.cmake 2>&1); then got=good; else got=wrong; fi
    if [ "$got" = "$1" ] && { [ -z "$4" ] || grep -q -- "$4" <<< "$msg"; }; then echo "ok    $2"; else echo "FAIL  $2 ($got): $msg"; bad=1; fi
}
try good  "the template"
try good  "a shelf nobody knows yet"  's/"INSTR"/"VOICES"/'
try good  "an effect without pitch"   's/"wind"/"effect"/; /"pitch"/d; s/"INSTR"/"FX"/'
try good  "umlauts and a break"       's/"name": "MY PLUGIN"/"name": "ENDE GELÄNDE"/'
try good  "without a tip"             '/"tip"/,/^  }/d; s/"beat": false,/"beat": false/'
try wrong "no JSON"                   's/"kind": "wind",/"kind" "wind"/'          'JSON'
try wrong "a line misspelled"         's/"pitch"/"pich"/'                         'pich'
try wrong "a colour's line misspelled" 's/"accent"/"acent"/'                      'acent'
try wrong "a kind that is none"       's/"wind"/"winds"/'                         'kind'
try wrong "a colour that is none"     's/#8ee6b0/#8ee6/'                          'accent'
try wrong "a shelf in small letters"  's/"INSTR"/"instr"/'                        'shelf'
try wrong "a shelf too long"          's/"INSTR"/"INSTRUMENTS"/'                  'shelf'
try wrong "a pitch that is none"      's/"mpe"/"yes"/'                            'pitch'
try wrong "no pitch"                  '/"pitch"/d'                                'pitch'
try wrong "another plugin's card"     's/"plugin": "MY PLUGIN"/"plugin": "OASE"/' 'OASE'
try wrong "a role that is none"       's/"lead"/"melody"/'                        'melody'
try wrong "a tip too long"            "s/One line/$(printf 'x%.0s' {1..220})/"    'tip text'
try wrong "beat in quotes"            's/false/"no"/'                             'beat'
try wrong "another format"            's/"swtdCard": 1/"swtdCard": 2/'            'swtdCard'
rm -rf "$t"; exit $bad
