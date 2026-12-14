import FWCore.ParameterSet.Config as cms

from DQMServices.Core.DQMEDAnalyzer import DQMEDAnalyzer
from DQMOffline.Trigger.HLTMuonOfflineAnalyzerTnP_cfi import hltMuonOfflineAnalyzerTnP

hltMuonTrackOfflineAnalyzerTnP = DQMEDAnalyzer(
    "HLTMuonTrackOfflineAnalyzerTnP",
    folderName=cms.string("HLT/Muon/DistributionsTnP"),
    hltProcessName=hltMuonOfflineAnalyzerTnP.hltProcessName,
    inputTags=hltMuonOfflineAnalyzerTnP.inputTags,
    tnpParams=hltMuonOfflineAnalyzerTnP.tnpParams.clone(),
    binParams=hltMuonOfflineAnalyzerTnP.binParams.clone(),
    probeMaxEta=cms.double(2.4),
    efficiencyProbeMinPt=cms.double(26.0),
    collections=cms.VPSet(
        cms.PSet(
            name=cms.string("L2"),
            src=cms.InputTag("hltL2MuonsFromL1TkMuon", "UpdatedAtVtx"),
            matchDeltaR=cms.double(0.3),
            matchRelPt=cms.double(-1.0),
        ),
        cms.PSet(
            name=cms.string("IO"),
            src=cms.InputTag("hltPhase2L3MuonFilter", "L3IOTracksFiltered"),
            matchDeltaR=cms.double(0.1),
            matchRelPt=cms.double(0.5),
        ),
        cms.PSet(
            name=cms.string("OI"),
            src=cms.InputTag("hltPhase2L3OIMuonTrackSelectionHighPurity"),
            matchDeltaR=cms.double(0.1),
            matchRelPt=cms.double(-1.0),
        ),
        cms.PSet(
            name=cms.string("MergedMuonTrack"),
            src=cms.InputTag("hltPhase2L3MuonMerged"),
            matchDeltaR=cms.double(0.1),
            matchRelPt=cms.double(-1.0),
        ),
    ),
)
