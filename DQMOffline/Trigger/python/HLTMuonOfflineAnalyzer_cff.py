import FWCore.ParameterSet.Config as cms

from DQMOffline.Trigger.HLTMuonOfflineAnalyzer_cfi import hltMuonOfflineAnalyzer
from DQMOffline.Trigger.HLTMuonOfflineAnalyzerTnP_cfi import hltMuonOfflineAnalyzerTnP
from DQMOffline.Trigger.HLTMuonTrackOfflineAnalyzerTnP_cfi import hltMuonTrackOfflineAnalyzerTnP

globalMuonParams = cms.PSet(
    d0Cut = cms.untracked.double(2.0),
    z0Cut = cms.untracked.double(25.0),
    recoMaxEtaCut = cms.untracked.double(2.4),
    recoMinEtaCut = cms.untracked.double(0.0),
    recoGlbMuCut = cms.untracked.bool(True),
    hltMaxEtaCut  = cms.untracked.double(2.4),
    hltMinEtaCut  = cms.untracked.double(0.0),
)

globalAnalyzer = hltMuonOfflineAnalyzer.clone()
globalAnalyzer.destination = "HLT/Muon/DistributionsGlobal"
globalAnalyzer.targetParams = globalMuonParams
#globalAnalyzer.probeParams = cms.PSet()

globalAnalyzerTnP = hltMuonOfflineAnalyzerTnP.clone()
globalAnalyzerTnP.targetParams = globalMuonParams.clone()

muonMonitorHLT = globalAnalyzerTnP.clone()
muonTrackMonitorHLT = hltMuonTrackOfflineAnalyzerTnP.clone()

refPathsList = cms.vstring(
    "HLT_Mu17_TrkIsoVVL_Mu8_TrkIsoVVL_DZ_v", # alive
    "HLT_Mu17_TrkIsoVVL_TkMu8_TrkIsoVVL_DZ_v",
    "HLT_Mu17_TrkIsoVVL_Mu8_TrkIsoVVL_v", # alive
    "HLT_Mu17_TrkIsoVVL_TkMu8_TrkIsoVVL_v",
    "HLT_TkMu17_TrkIsoVVL_TkMu8_TrkIsoVVL_v",
    "HLT_TkMu17_TrkIsoVVL_TkMu8_TrkIsoVVL_DZ_v"
    "HLT_Mu18_Mu9_DZ_v",
    "HLT_Mu18_Mu9_v",
    "HLT_Mu18_Mu9_SameSign_DZ_v",
    "HLT_Mu18_Mu9_SameSign_v" # alive
    )

globalAnalyzerRef = hltMuonOfflineAnalyzer.clone()
globalAnalyzerRef.destination = "HLT/Muon/DistributionsGlobal"
globalAnalyzerRef.targetParams = globalMuonParams
globalAnalyzerRef.hltPathsToCheck = refPathsList
globalAnalyzerRef.requiredTriggers = cms.untracked.vstring(
    "HLT_Mu17_TrkIsoVVL_v")

#globalAnalyzerRef.probeParams = cms.PSet()

refPathsList19 =  cms.vstring(
    "HLT_Mu23_Mu12_DZ_v",
    "HLT_Mu23_Mu12_v"
    )

globalAnalyzerRef19 = hltMuonOfflineAnalyzer.clone()
globalAnalyzerRef19.destination = "HLT/Muon/DistributionsGlobal"
globalAnalyzerRef19.targetParams = globalMuonParams
globalAnalyzerRef19.hltPathsToCheck = refPathsList19
globalAnalyzerRef19.requiredTriggers = cms.untracked.vstring(
    "HLT_Mu19_TrkIsoVVL_v")

#globalAnalyzerRef19.probeParams = cms.PSet()

hltMuonOfflineAnalyzers = cms.Sequence(
    globalAnalyzer  *
    globalAnalyzerTnP *
    globalAnalyzerRef  *
    globalAnalyzerRef19
)

from Configuration.Eras.Modifier_pA_2016_cff import pA_2016
from Configuration.Eras.Modifier_ppRef_2017_cff import ppRef_2017
from Configuration.ProcessModifiers.pp_on_AA_cff import pp_on_AA
from Configuration.Eras.Modifier_phase2_common_cff import phase2_common

for muAna in [globalAnalyzer.targetParams, 
              globalAnalyzerRef.targetParams]:
    for e in [pA_2016, ppRef_2017, pp_on_AA]:
	    e.toModify(muAna, ptCut_Jpsi = cms.untracked.double( 5.0))
for muAna in [globalAnalyzer.binParams, 
              globalAnalyzerRef.binParams]:
    for e in [pA_2016, ppRef_2017, pp_on_AA]:
	    e.toModify(muAna, ptCoarse = cms.untracked.vdouble(0.,1.,2.,3.,4.,5.,7.,9.,12.,15.,20.,30.,40.))

phase2_common.toModify(muonMonitorHLT,
    hltPathsToCheck = cms.vstring(
        "HLT_IsoMu24_FromL1TkMuon",
        "HLT_Mu50_FromL1TkMuon",
    ),
)
phase2_binParams = dict(
    NVertex = cms.untracked.vdouble(*[float(x) for x in range(0, 251, 10)]),
    z0 = cms.untracked.vdouble(100, -25.0, 25.0),
)
phase2_common.toModify(muonMonitorHLT.binParams, **phase2_binParams)
phase2_common.toModify(muonTrackMonitorHLT.binParams, **phase2_binParams)
phase2_tnpParams = dict(
    tagMinPt = cms.untracked.double(26.0),
    tagTriggers = cms.untracked.vstring("HLT_IsoMu24_FromL1TkMuon"),
    tagFilterSubstrings = cms.untracked.vstring(
        "hltL3crIsoL1TkSingleMu22L3f24QL3trkIsoRegionalNewFiltered0p07EcalHcalHgcalTrk"
    ),
    probePtCuts = cms.VPSet(
        cms.PSet(pattern = cms.string("Mu50_FromL1TkMuon"), minPt = cms.double(52.0)),
        cms.PSet(pattern = cms.string("IsoMu24_FromL1TkMuon"), minPt = cms.double(26.0)),
    ),
)
phase2_common.toModify(muonMonitorHLT.tnpParams, **phase2_tnpParams)
phase2_common.toModify(muonTrackMonitorHLT.tnpParams, **phase2_tnpParams)
phase2_common.toModify(muonMonitorHLT,
    stageMuonCollections = cms.VPSet(
        cms.PSet(
            name = cms.string("L3MuonNoID"),
            src = cms.InputTag("hltPhase2L3MuonsNoID"),
            matchDeltaR = cms.double(0.1),
        ),
        cms.PSet(
            name = cms.string("L3Muon"),
            src = cms.InputTag("hltPhase2L3Muons"),
            matchDeltaR = cms.double(0.1),
        ),
    ),
)
