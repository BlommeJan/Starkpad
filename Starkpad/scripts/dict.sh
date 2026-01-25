#!/usr/bin/env bash
set -euo pipefail

# Output directory (project suggestions folder)
SUGGEST_DIR="/home/arduino/Starkpad/lv_port_linux/ui-config/suggestions"
DICT_PATH="${SUGGEST_DIR}/base_dict.txt"
BIGRAMS_PATH="${SUGGEST_DIR}/base_bigrams.txt"

TOP_FOLLOWERS=8       # keep top N next-words per key (fast)
MIN_BIGRAM_COUNT=20   # prune noisy pairs (raise = smaller, lower = bigger)

# Create target dir if needed
mkdir -p "${SUGGEST_DIR}"

tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT

echo "[1/4] Downloading wordlists..."
curl -fsSL \
  "https://raw.githubusercontent.com/first20hours/google-10000-english/master/google-10000-english.txt" \
  -o "${tmp}/google10k.txt"

curl -fsSL \
  "https://raw.githubusercontent.com/hermitdave/FrequencyWords/master/content/2018/en/en_50k.txt" \
  -o "${tmp}/en_50k.txt"

echo "[2/4] Building dictionary (merged, cleaned, frequency-ranked)..."
# FrequencyWords format: "word count", take first field
awk '{print $1}' "${tmp}/en_50k.txt" > "${tmp}/en_50k_words.txt"

# Process google10k (already frequency-sorted, most common first)
cat "${tmp}/google10k.txt" \
  | tr 'A-Z' 'a-z' \
  | grep -E "^[a-z][a-z']{1,}$" \
  > "${tmp}/google10k_clean.txt"

# Process en_50k words  
cat "${tmp}/en_50k_words.txt" \
  | tr 'A-Z' 'a-z' \
  | grep -E "^[a-z][a-z']{1,}$" \
  > "${tmp}/en_50k_clean.txt"

# Merge with google10k first (higher priority), remove duplicates while preserving order
cat "${tmp}/google10k_clean.txt" "${tmp}/en_50k_clean.txt" \
  | awk '!seen[$0]++' \
  > "${tmp}/dict_base.txt"

# Inject must-have words at the front (high priority)
cat > "${tmp}/dict_priority.txt" <<'EOF'
jan
starkpad
lvgl
svelte
flutter
docker
github
figma
blender
vscode
cursor
linux
arduino
raspberry
EOF

# Merge priority words first, then base dict, remove duplicates while preserving order
cat "${tmp}/dict_priority.txt" "${tmp}/dict_base.txt" \
  | awk '!seen[$0]++' \
  > "${tmp}/dict_final.txt"
cp "${tmp}/dict_final.txt" "${DICT_PATH}"

echo "[3/4] Downloading corpus for bigrams (Norvig big.txt) and building bigrams..."
curl -fsSL "https://norvig.com/big.txt" -o "${tmp}/big.txt"

# Tokenize into one word per line (keeps apostrophes for don't, i'm, etc)
tr 'A-Z' 'a-z' < "${tmp}/big.txt" \
  | tr -cs "a-z'" '\n' \
  | grep -E "^[a-z][a-z']{1,}$" \
  > "${tmp}/tokens.txt"

# Build bigram counts: (w1 w2) -> count
# Output: count<TAB>w1<TAB>w2
paste "${tmp}/tokens.txt" <(tail -n +2 "${tmp}/tokens.txt") \
  | awk 'NF==2{print $1 "\t" $2}' \
  | sort \
  | uniq -c \
  | awk '{print $1 "\t" $2 "\t" $3}' \
  | awk -v MIN="${MIN_BIGRAM_COUNT}" '$1 >= MIN {print $1 "\t" $2 "\t" $3}' \
  > "${tmp}/bigram_counts.tsv"

# Reformat into model format:
# w1<TAB>next1:count next2:count ... (top N per w1)
# First sort by w1 then count desc
awk -F'\t' '{print $2 "\t" $3 "\t" $1}' "${tmp}/bigram_counts.tsv" \
  | sort -t $'\t' -k1,1 -k3,3nr \
  | awk -F'\t' -v TOP="${TOP_FOLLOWERS}" '
  BEGIN { prev=""; n=0; }
  {
    w1=$1; w2=$2; c=$3;
    if (w1 != prev) {
      if (prev != "") printf "\n";
      printf "%s\t", w1;
      prev=w1; n=0;
    }
    if (n < TOP) {
      if (n > 0) printf " ";
      printf "%s:%d", w2, c;
      n++;
    }
  }
  END { printf "\n"; }
' > "${tmp}/bigrams_final.txt"

cp "${tmp}/bigrams_final.txt" "${BIGRAMS_PATH}"

echo "[4/4] Done."
echo ""
echo "Output files:"
echo "  dict_path    = ${DICT_PATH}"
echo "  bigrams_path = ${BIGRAMS_PATH}"
echo ""
echo "Sizes:"
wc -l "${DICT_PATH}" "${BIGRAMS_PATH}" | sed 's/^/  /'
