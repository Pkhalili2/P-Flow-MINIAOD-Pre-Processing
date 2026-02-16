# File: MyAnalysis/AK8FlatTreeProducer/test/runFlatTree_ak15cfg.py

import FWCore.ParameterSet.Config as cms
import os
from FWCore.ParameterSet.VarParsing import VarParsing

options = VarParsing('analysis')
options.register(
    'inputList',
    '',
    VarParsing.multiplicity.singleton,
    VarParsing.varType.string,
    'Text file with one input ROOT file per line (xrootd URLs or file: paths).'
)
options.register(
    'maxEvents',
    -1,
    VarParsing.multiplicity.singleton,
    VarParsing.varType.int,
    'Max events to process (-1=all).'
)
options.register(
    'outputFile',
    '',
    VarParsing.multiplicity.singleton,
    VarParsing.varType.string,
    'Output ROOT file name (enables TFileService).'
)
options.register(
    'useInputDirs',
    0,
    VarParsing.multiplicity.singleton,
    VarParsing.varType.int,
    '1 = scan input_dirs for .root files (legacy). 0 = use inputList.'
)
options.register(
    'isSignal',
    1,
    VarParsing.multiplicity.singleton,
    VarParsing.varType.int,
    '1=True, 0=False'
)
options.register(
    'doSplit',
    0,
    VarParsing.multiplicity.singleton,
    VarParsing.varType.int,
    '1=True (write Events_train/val/test trees), 0=False (write Events tree).'
)
options.parseArguments()

process = cms.Process("FLATTREE")

process.load("FWCore.MessageService.MessageLogger_cfi")
process.MessageLogger.cerr.FwkReport.reportEvery = 10000

process.maxEvents = cms.untracked.PSet(
    input=cms.untracked.int32(options.maxEvents)
)

process.options = cms.untracked.PSet(
    wantSummary=cms.untracked.bool(True)
)

input_dirs = [
    # "/hdfs/store/user/abdollah/ExoHiggs_WithAK15/MiniAOD/WJet_HT400_600",
    # "/hdfs/store/user/abdollah/ExoHiggs_WithAK15/MiniAOD/WJet_HT600_800",
    # "/hdfs/store/user/abdollah/ExoHiggs_WithAK15/MiniAOD/WJet_HT800_1200",
    # "/hdfs/store/user/abdollah/ExoHiggs_WithAK15/MiniAOD/WJet_HT100_200",
    # "/hdfs/store/user/abdollah/ExoHiggs_WithAK15/MiniAOD/WJet_HT200_400",
    # "/hdfs/store/user/abdollah/ExoHiggs_WithAK15/MiniAOD/WJet_HT2500_Inf",
    # "/hdfs/store/user/abdollah/ExoHiggs_WithAK15/MiniAOD/WJet_HT1200_2500",
    # "/hdfs/store/user/abdollah/ExoHiggs_WithAK15/MiniAOD/8bjets"
    # "/hdfs/store/user/abdollah/ExoHiggs_WithAK15/MiniAOD/8bjets_Extra"
]

def build_file_list_from_dirs(dirs):
    out = []
    for directory in dirs:
        if not directory or not os.path.isdir(directory):
            continue
        for fname in os.listdir(directory):
            if fname.endswith(".root"):
                out.append(f"file:{os.path.join(directory, fname)}")
    return out

def build_file_list_from_input_list(path):
    out = []
    if not path:
        return out
    if not os.path.exists(path):
        raise RuntimeError(f"inputList file not found: {path}")
    with open(path, "r") as f:
        for line in f:
            s = line.strip()
            if not s or s.startswith("#"):
                continue
            out.append(s)
    return out

file_list = []
if int(options.useInputDirs) == 1:
    file_list = build_file_list_from_dirs(input_dirs)
else:
    file_list = build_file_list_from_input_list(options.inputList)

if len(file_list) == 0:
    raise RuntimeError(
        "No input files provided. Use inputList=<filelist.txt> (recommended) or useInputDirs=1."
    )

process.source = cms.Source(
    "PoolSource",
    fileNames=cms.untracked.vstring(*file_list),
    duplicateCheckMode=cms.untracked.string('noDuplicateCheck'),
    skipBadFiles=cms.untracked.bool(True)
)

# Enable output if requested. Required for Condor output control.
if options.outputFile and options.outputFile.strip():
    process.TFileService = cms.Service(
        "TFileService",
        fileName=cms.string(options.outputFile.strip())
    )

process.ak15FlatTree = cms.EDAnalyzer(
    "AK15FlatTreeProducer",
    recoJets=cms.InputTag("selectedPatJetsAK15PFCHS", "", "NANO"),
    muons=cms.InputTag("slimmedMuons"),
    electrons=cms.InputTag("slimmedElectrons"),
    isSignal=cms.bool(bool(int(options.isSignal))),
    doSplit=cms.bool(bool(int(options.doSplit)))
)

process.p = cms.Path(process.ak15FlatTree)
