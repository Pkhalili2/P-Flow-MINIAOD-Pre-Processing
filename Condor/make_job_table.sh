#!/usr/bin/env bash
set -euo pipefail

mkdir -p logs
: > condor/job_table.txt

for f in filelists/chunks/*.txt; do
  base="$(basename "$f")"         #TTToHadronic_0007.txt
  tag="${base%_*}"                #TTToHadronic
  chunk="${base##*_}"
  chunk="${chunk%.txt}"           #0007
  echo "${tag} ${chunk} ${f}" >> condor/job_table.txt
done

echo "Wrote condor/job_table.txt with $(wc -l < condor/job_table.txt) jobs."


#!/usr/bin/env bash
#File: condor/make_job_table.sh
set -euo pipefail

DATASETS_FILE="${DATASETS_FILE:-condor/datasets.txt}"
DO_SPLIT_DEFAULT="${DO_SPLIT_DEFAULT:-0}"   #recommended 0 for Condor production

mkdir -p logs
: > condor/job_table.txt

if [[ ! -f "${DATASETS_FILE}" ]]; then
  echo "ERROR: datasets file not found: ${DATASETS_FILE}"
  exit 1
fi

#Build an associative map TAG -> IS_SIGNAL
declare -A IS_SIGNAL_MAP
while read -r TAG IS_SIGNAL DSET; do
  [[ -z "${TAG}" ]] && continue
  [[ "${TAG}" =~ ^# ]] && continue
  IS_SIGNAL_MAP["${TAG}"]="${IS_SIGNAL}"
done < "${DATASETS_FILE}"

#Iterate all chunk lists and build job table lines
shopt -s nullglob
for f in filelists/chunks/*.txt; do
  base="$(basename "$f")"       #e.g. TTToHadronic_0007.txt
  tag="${base%_*}"              #TTToHadronic
  chunk="${base##*_}"           #0007.txt
  chunk="${chunk%.txt}"         #0007

  if [[ -z "${IS_SIGNAL_MAP[${tag}]:-}" ]]; then
    echo "ERROR: No IS_SIGNAL entry for tag '${tag}' in ${DATASETS_FILE}"
    exit 1
  fi

  is_signal="${IS_SIGNAL_MAP[${tag}]}"
  do_split="${DO_SPLIT_DEFAULT}"

  echo "${tag} ${chunk} ${f} ${is_signal} ${do_split}" >> condor/job_table.txt
done

N="$(wc -l < condor/job_table.txt | tr -d ' ')"
if [[ "${N}" -eq 0 ]]; then
  echo "ERROR: job_table.txt is empty. Did you run condor/make_filelists.sh first?"
  exit 1
fi

echo "Wrote condor/job_table.txt with ${N} jobs."
echo "First few lines:"
head -n 5 condor/job_table.txt
