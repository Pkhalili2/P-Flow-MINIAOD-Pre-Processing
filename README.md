# P-Flow-MINIAOD-Pre-Processing: Jet Data Preprocessing Framework for High Energy Physics Analysis with Updated Condor Pipeline

This repository contains CMSSW modules and helper scripts designed to preprocess CMS MINIAOD files into flat `TTree` ROOT files for machine learning training and physics analysis.

The framework supports AK8 and AK15 jets and is designed for both:

- Local, single-job processing
- Large-scale distributed production using HTCondor

By default, the updated producer writes **one ROOT output file per job**. Train/validation/test splitting should be performed after merging outputs (recommended for large-scale production).

---

# 1. Local CMSSW Setup and Compilation

These steps assume you are working inside a CMSSW release area such as:

```

~/CMSSW_14_0_15/

```
## Step 1: Setup CMS environment

```bash
source /cvmfs/cms.cern.ch/cmsset_default.sh
````

If running at UW-Madison:

```bash
source /afs/hep.wisc.edu/cms/setup/bashrc
```

## Step 2: Enter CMSSW source directory

```bash
cd CMSSW_14_0_15/src
```

## Step 3: Initialize local environment

```bash
cmsenv
```

## Step 4: Compile

```bash
scram b -j8
```

---

# 2. Running the Preprocessing Locally

Navigate to the configuration directory:

```bash
cd $CMSSW_BASE/src/MyAnalysis/AK8FlatTreeProducer/test
```

## Recommended: Use inputList

Create a text file listing MINIAOD files:

```
root://cms-xrd-global.cern.ch//store/...
root://cms-xrd-global.cern.ch//store/...
```

Then run:

```bash
cmsRun runFlatTree_ak15cfg.py \
    inputList=my_files.txt \
    outputFile=ak15_output.root \
    maxEvents=-1 \
    isSignal=0 \
    doSplit=0
```

### Arguments

* `inputList` : text file with one input ROOT file per line
* `outputFile` : name of output ROOT file
* `maxEvents` : number of events (-1 = all)
* `isSignal` : 1 for signal, 0 for background
* `doSplit` : 1 to create train/val/test trees in same file, 0 to create single tree (recommended)

## Output

By default (`doSplit=0`) one file is produced:

```
ak15_output.root
```

Containing a single TTree named:

```
Events
```

If `doSplit=1`, the file contains:

```
Events_train
Events_val
Events_test
```

---

# 3. Large-Scale Processing with HTCondor

The `condor/` directory contains scripts to:

* Query DAS for all files in a CMS dataset
* Split file lists into chunks
* Automatically create one Condor job per chunk
* Process the entire dataset in parallel
* Produce one output ROOT file per chunk

## Directory Structure

```
condor/
    submit_all.sh
    submit_ak15.sub
    run_cmssw_ak15.sh
    make_filelists.sh
    make_job_table.sh
    datasets.txt
```

---

# 4. Condor Setup Procedure

## Step 1: Create CMS Proxy

Before submitting jobs:

```bash
voms-proxy-init -voms cms -valid 128:00:00
export X509_USER_PROXY=$(voms-proxy-info -path)
```

Verify:

```bash
voms-proxy-info
```

---

## Step 2: Define Datasets

Edit:

```
condor/datasets.txt
```

Format:

```
<TAG> <IS_SIGNAL> <DAS_DATASET_PATH>
```

Example:

```
TTToHadronic 0 /TTToHadronic_TuneCP5_13TeV-powheg-pythia8/RunIISummer20UL18MiniAODv2-.../MINIAODSIM
```

---

## Step 3: Submit Everything at Once

From the repository top level:

```bash
FILES_PER_JOB=10 bash condor/submit_all.sh
```

This performs:

1. Creates `MyAnalysis.tgz`
2. Queries DAS for every file in each dataset
3. Splits files into chunks of size `FILES_PER_JOB`
4. Creates `condor/job_table.txt`
5. Submits one Condor job per chunk

You do not need to manually count files.

---

## Step 4: Monitor Jobs

```bash
condor_q $USER
```

To inspect a running job:

```bash
condor_tail -f <cluster>.<proc>
```

---

## Step 5: Merge Outputs

Each job produces:

```
ak15_<TAG>_<CHUNKID>.root
```

After jobs finish:

```bash
mkdir -p outputs

hadd -f outputs/ak15_TTToHadronic.root ak15_TTToHadronic_*.root
hadd -f outputs/ak15_TTTo2L2Nu.root ak15_TTTo2L2Nu_*.root
hadd -f outputs/ak15_TTToSemiLeptonic.root ak15_TTToSemiLeptonic_*.root
```

---

# 5. Important Notes for Condor

## Proxy Handling

The submit file uses:

```
use_x509userproxy = true
```

Do not hardcode `/tmp/x509up_*`.

Always export:

```bash
export X509_USER_PROXY=$(voms-proxy-info -path)
```

before submission.

---

## Recommended Production Mode

For Condor production:

```
doSplit=0
```

Then perform dataset splitting after merging, once, deterministically.

This avoids inconsistent splits across chunk jobs.

---

# 6. Post-Processing Utilities

You may split a merged file later using custom scripts or ML pipeline splitting logic.

---

# 7. Machine Learning Training Example (ParticleNet)

After merging:

```bash
PATH_TO_SAMPLES=/path/to/outputs/
```

Train:

```bash
python weaver/train.py \
    --data-train "${PATH_TO_SAMPLES}ak15_train.root" \
    --data-val "${PATH_TO_SAMPLES}ak15_val.root" \
    --data-config ... \
    --network-config ... \
    --model-prefix output/model \
    --gpus "0" \
    --batch-size 128 \
    --num-epochs 20
```

Predict:

```bash
python weaver/train.py --predict \
    --data-test "${PATH_TO_SAMPLES}ak15_test.root" \
    --network-config ... \
    --model-prefix output/model_best_epoch_state.pt \
    --predict-output output/predictions.root
```

---
