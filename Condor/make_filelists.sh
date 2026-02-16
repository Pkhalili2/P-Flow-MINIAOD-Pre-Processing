#!/usr/bin/env bash
#File: condor/make_filelists.sh
set -euo pipefail

FILES_PER_JOB="${FILES_PER_JOB:-10}"
DATASETS_FILE="${DATASETS_FILE:-condor/datasets.txt}"

mkdir -p filelists/raw filelists/chunks

if [[ ! -f "${DATASETS_FILE}" ]]; then
  echo "ERROR: datasets file not found: ${DATASETS_FILE}"
  echo "Create it at condor/datasets.txt (see example in this repo)."
  exit 1
fi

echo "Using FILES_PER_JOB=${FILES_PER_JOB}"
echo "Reading datasets from ${DATASETS_FILE}"

#datasets.txt format:
#  <TAG> <IS_SIGNAL> <DAS_DATASET_PATH>
#Example:
#  TTToHadronic 0 /TTToHadronic_TuneCP5_13TeV-powheg-pythia8/RunIISummer20UL18MiniAODv2-.../MINIAODSIM

while read -r TAG IS_SIGNAL DSET; do
  [[ -z "${TAG}" ]] && continue
  [[ "${TAG}" =~ ^# ]] && continue

  if [[ -z "${IS_SIGNAL}" || -z "${DSET}" ]]; then
    echo "ERROR: bad line in ${DATASETS_FILE}: '${TAG} ${IS_SIGNAL:-} ${DSET:-}'"
    exit 1
  fi

  echo "------------------------------------------------------------"
  echo "Querying DAS for TAG=${TAG} IS_SIGNAL=${IS_SIGNAL}"
  echo "Dataset: ${DSET}"

  RAW_OUT="filelists/raw/${TAG}.txt"
  CHUNK_PREFIX="filelists/chunks/${TAG}_"

  #Query file names, prefix with global redirector
  #DAS returns /store/...; this makes root://cms-xrd-global.cern.ch//store/...
  dasgoclient -query="file dataset=${DSET}" \
    | awk '{print "root://cms-xrd-global.cern.ch/" $0}' \
    > "${RAW_OUT}"

  NFILES="$(wc -l < "${RAW_OUT}" | tr -d ' ')"
  echo "Found ${NFILES} files."

  if [[ "${NFILES}" -eq 0 ]]; then
    echo "ERROR: DAS returned 0 files for ${TAG}. Check your dataset path."
    exit 1
  fi

  #Remove any old chunks and split
  rm -f "${CHUNK_PREFIX}"*.txt

  split -l "${FILES_PER_JOB}" -d -a 4 "${RAW_OUT}" "${CHUNK_PREFIX}"
  for f in "${CHUNK_PREFIX}"*; do mv "$f" "$f.txt"; done

  NCHUNKS="$(ls -1 "${CHUNK_PREFIX}"*.txt | wc -l | tr -d ' ')"
  echo "Created ${NCHUNKS} chunks for ${TAG} in filelists/chunks/"
done < "${DATASETS_FILE}"

echo "------------------------------------------------------------"
echo "Done generating chunk lists."
