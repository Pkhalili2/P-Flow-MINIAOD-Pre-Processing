#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "${SCRIPT_DIR}/.." && pwd)"

FILES_PER_JOB="${FILES_PER_JOB:-10}"

echo "Repository root: ${REPO_ROOT}"
echo "FILES_PER_JOB=${FILES_PER_JOB}"

#Ensure proxy exists
if [[ -z "${X509_USER_PROXY:-}" ]]; then
  echo "WARNING: X509_USER_PROXY is not set."
  echo "Run:"
  echo "  voms-proxy-init -voms cms -valid 128:00:00"
  echo "  export X509_USER_PROXY=\$(voms-proxy-info -path)"
fi

mkdir -p "${REPO_ROOT}/logs"

echo "Creating MyAnalysis.tgz ..."
cd "${REPO_ROOT}"
tar -czf MyAnalysis.tgz MyAnalysis

echo "Generating DAS filelists and chunks ..."
FILES_PER_JOB="${FILES_PER_JOB}" bash "${REPO_ROOT}/condor/make_filelists.sh"

echo "Building condor/job_table.txt ..."
bash "${REPO_ROOT}/condor/make_job_table.sh"

echo "Submitting jobs ..."
condor_submit "${REPO_ROOT}/condor/submit_ak15.sub"

echo "Done. Monitor with: condor_q $USER"
