import FWCore.ParameterSet.Config as cms

from DQMServices.Core.DQMEDAnalyzer import DQMEDAnalyzer
from DQMOffline.Trigger.HLTMuonOfflineAnalyzer_cfi import hltMuonOfflineAnalyzer

hltMuonOfflineAnalyzerTnP = DQMEDAnalyzer(
    'HLTMuonOfflineAnalyzerTnP',
    hltProcessName=hltMuonOfflineAnalyzer.hltProcessName,
    destination=cms.untracked.string("HLT/Muon/DistributionsTnP"),
    hltPathsToCheck=cms.vstring(
        "HLT_IsoMu24_v",
        "HLT_Mu50_v",
        "HLT_CascadeMu100_v",
        "HLT_HighPtTkMu100_v",
        "HLT_Mu17_TrkIsoVVL_Mu8_TrkIsoVVL_DZ_v",
    ),
    inputTags=hltMuonOfflineAnalyzer.inputTags,
    binParams=hltMuonOfflineAnalyzer.binParams,
    plotCuts=hltMuonOfflineAnalyzer.plotCuts.clone(L3DeltaR=cms.untracked.double(0.10)),
    requiredTriggers=hltMuonOfflineAnalyzer.requiredTriggers,
    targetParams=hltMuonOfflineAnalyzer.targetParams,
    probeParams=hltMuonOfflineAnalyzer.probeParams,
    tnpParams=cms.PSet(
        tagMinPt=cms.untracked.double(27.0),
        tagTriggers=cms.untracked.vstring(),
        tagFilterSubstrings=cms.untracked.vstring("IsoMu24"),
        tagMatchDeltaR=cms.untracked.double(0.1),
        requireTightID=cms.untracked.bool(True),
        requireTightPFIso=cms.untracked.bool(True),
        pfIsoCut=cms.untracked.double(0.15),
        pairMassMin=cms.untracked.double(81.0),
        pairMassMax=cms.untracked.double(101.0),
        requireOppositeCharge=cms.untracked.bool(True),
        probePtCuts=cms.VPSet(
            cms.PSet(pattern=cms.string("Mu50"), minPt=cms.double(52.0)),
            cms.PSet(pattern=cms.string("CascadeMu100"), minPt=cms.double(52.0)),
            cms.PSet(pattern=cms.string("HighPtTkMu100"), minPt=cms.double(52.0)),
            cms.PSet(pattern=cms.string("Mu24"), minPt=cms.double(26.0)),
            cms.PSet(pattern=cms.string("Mu8"), minPt=cms.double(10.0)),
        ),
    ),
    stageMuonCollections=cms.VPSet(),
)
