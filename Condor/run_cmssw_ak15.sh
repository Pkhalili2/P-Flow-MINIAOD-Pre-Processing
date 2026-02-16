#!/usr/bin/env bash
set -euo pipefail

# Arguments:
#  1 DATASET_TAG
#  2 CHUNK_ID
#  3 INPUT_LIST   (path relative to repo top; transferred by condor)
#  4 CMSSW_VERSION
#  5 SCRAM_ARCH
#  6 IS_SIGNAL    (0/1)
#  7 DO_SPLIT     (0/1)  -- recommended 0 for Condor production
DATASET_TAG="${1:?missing DATASET_TAG}"
CHUNK_ID="${2:?missing CHUNK_ID}"
INPUT_LIST="${3:?missing INPUT_LIST}"
CMSSW_VERSION="${4:-CMSSW_14_0_15}"
SCRAM_ARCH="${5:-el8_amd64_gcc12}"
IS_SIGNAL="${6:-0}"
DO_SPLIT="${7:-0}"

OUTROOT="ak15_${DATASET_TAG}_${CHUNK_ID}.root"

echo "[$(date)] Host: $(hostname)"
echo "[$(date)] PWD:  $(pwd)"
echo "[$(date)] DATASET_TAG=${DATASET_TAG} CHUNK_ID=${CHUNK_ID}"
echo "[$(date)] INPUT_LIST=${INPUT_LIST}"
echo "[$(date)] CMSSW_VERSION=${CMSSW_VERSION} SCRAM_ARCH=${SCRAM_ARCH}"
echo "[$(date)] IS_SIGNAL=${IS_SIGNAL} DO_SPLIT=${DO_SPLIT}"
echo "[$(date)] OUTROOT=${OUTROOT}"
ls -lah

# Proxy info (xrootd)
if [[ -n "${X509_USER_PROXY:-}" ]]; then
  echo "[$(date)] X509_USER_PROXY=${X509_USER_PROXY}"
  ls -l "${X509_USER_PROXY}" || true
else
  echo "[$(date)] WARNING: X509_USER_PROXY not set; xrootd reads may fail."
fi

source /cvmfs/cms.cern.ch/cmsset_default.sh
if [[ -f /afs/hep.wisc.edu/cms/setup/bashrc ]]; then
  source /afs/hep.wisc.edu/cms/setup/bashrc
fi
export SCRAM_ARCH="${SCRAM_ARCH}"

JOBDIR="${_CONDOR_SCRATCH_DIR:-$(pwd)}"
echo "[$(date)] JOBDIR=${JOBDIR}"

# Create CMSSW area in job sandbox
scramv1 project CMSSW "${CMSSW_VERSION}"
cd "${CMSSW_VERSION}/src"
eval "$(scramv1 runtime -sh)"

# Unpack analysis package tarball shipped by condor
cd "${JOBDIR}"
tar -xzf MyAnalysis.tgz

# Stage MyAnalysis into CMSSW/src
cd "${JOBDIR}/${CMSSW_VERSION}/src"
mkdir -p MyAnalysis
rsync -a --delete "${JOBDIR}/MyAnalysis/" "MyAnalysis/"

# Build
scram b -j 4

# Run cmsRun
cd "MyAnalysis/AK8FlatTreeProducer/test"

cmsRun runFlatTree_ak15cfg.py \
  inputList="${JOBDIR}/${INPUT_LIST}" \
  outputFile="${JOBDIR}/${OUTROOT}" \
  maxEvents=-1 \
  isSignal="${IS_SIGNAL}" \
  doSplit="${DO_SPLIT}"

cd "${JOBDIR}"
ls -lh "${OUTROOT}"
echo "[$(date)] Done."
