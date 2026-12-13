#include "DQMOffline/Trigger/interface/HLTMuonMatchAndPlotTnPContainer.h"

#include "FWCore/MessageLogger/interface/MessageLogger.h"
#include "FWCore/Common/interface/TriggerNames.h"

using namespace std;
using namespace edm;
using namespace reco;
using namespace trigger;

HLTMuonMatchAndPlotTnPContainer::HLTMuonMatchAndPlotTnPContainer(ConsumesCollector&& iC, const ParameterSet& pset) {
  plotters_.clear();
  string hltProcessName = pset.getParameter<string>("hltProcessName");
  ParameterSet inputTags = pset.getParameter<ParameterSet>("inputTags");
  InputTag resTag = inputTags.getParameter<InputTag>("triggerResults");
  InputTag sumTag = inputTags.getParameter<InputTag>("triggerSummary");
  resTag = InputTag(resTag.label(), resTag.instance(), hltProcessName);
  sumTag = InputTag(sumTag.label(), sumTag.instance(), hltProcessName);
  trigSummaryToken_ = iC.consumes<TriggerEvent>(sumTag);
  trigResultsToken_ = iC.consumes<TriggerResults>(resTag);
  bsToken_ = iC.consumes<BeamSpot>(inputTags.getParameter<InputTag>("beamSpot"));
  muonToken_ = iC.consumes<MuonCollection>(inputTags.getParameter<InputTag>("recoMuon"));
  pvToken_ = iC.consumes<VertexCollection>(inputTags.getParameter<InputTag>("offlinePVs"));
}

void HLTMuonMatchAndPlotTnPContainer::addPlotter(const edm::ParameterSet& pset,
                                                 std::string path,
                                                 std::string label,
                                                 bool islastfilter) {
  plotters_.emplace_back(pset, std::move(path), std::move(label), islastfilter);
}

void HLTMuonMatchAndPlotTnPContainer::beginRun(DQMStore::IBooker& iBooker,
                                               const edm::Run& iRun,
                                               const edm::EventSetup& iSetup) {
  for (auto& plotter : plotters_)
    plotter.beginRun(iBooker, iRun, iSetup);
}

void HLTMuonMatchAndPlotTnPContainer::endRun(const edm::Run& iRun, const edm::EventSetup& iSetup) {
  for (auto& plotter : plotters_)
    plotter.endRun(iRun, iSetup);
}

void HLTMuonMatchAndPlotTnPContainer::analyze(const edm::Event& iEvent, const edm::EventSetup&) {
  Handle<TriggerEvent> triggerSummary;
  iEvent.getByToken(trigSummaryToken_, triggerSummary);
  if (!triggerSummary.isValid()) {
    LogError("HLTMuonMatchAndPlotTnP") << "Missing triggerSummary collection" << endl;
    return;
  }

  Handle<TriggerResults> triggerResults;
  iEvent.getByToken(trigResultsToken_, triggerResults);
  if (!triggerResults.isValid()) {
    LogError("HLTMuonMatchAndPlotTnP") << "Missing triggerResults collection" << endl;
    return;
  }
  const edm::TriggerNames& trigNames = iEvent.triggerNames(*triggerResults);

  Handle<MuonCollection> allMuons;
  iEvent.getByToken(muonToken_, allMuons);
  if (!allMuons.isValid()) {
    LogError("HLTMuonMatchAndPlotTnP") << "Missing muon collection " << endl;
    return;
  }

  Handle<BeamSpot> beamSpot;
  iEvent.getByToken(bsToken_, beamSpot);
  if (!beamSpot.isValid()) {
    LogError("HLTMuonMatchAndPlotTnP") << "Missing beam spot collection " << endl;
    return;
  }

  Handle<VertexCollection> vertices;
  iEvent.getByToken(pvToken_, vertices);
  if (!vertices.isValid()) {
    LogError("HLTMuonMatchAndPlotTnP") << "Missing vertices collection " << endl;
    return;
  }

  for (auto& plotter : plotters_)
    plotter.analyze(allMuons, beamSpot, vertices, triggerSummary, triggerResults, trigNames);
}
