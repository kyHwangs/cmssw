#include "DQMOffline/Trigger/interface/HLTMuonMatchAndPlotTnPContainer.h"

#include "FWCore/MessageLogger/interface/MessageLogger.h"
#include "FWCore/Common/interface/TriggerNames.h"

using namespace std;
using namespace edm;
using namespace reco;
using namespace trigger;

HLTMuonMatchAndPlotTnPContainer::HLTMuonMatchAndPlotTnPContainer(ConsumesCollector&& iC, const ParameterSet& pset) {
  plotters_.clear();
  stageMuonPlotters_.clear();
  stageMuonTokens_.clear();
  stageMuonMatchDeltaR_.clear();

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

  if (pset.existsAs<vector<ParameterSet>>("stageMuonCollections")) {
    const vector<ParameterSet> stageColls = pset.getParameter<vector<ParameterSet>>("stageMuonCollections");
    for (auto const& coll : stageColls) {
      const string name = coll.getParameter<string>("name");
      stageMuonTokens_.push_back(iC.mayConsume<MuonCollection>(coll.getParameter<InputTag>("src")));
      stageMuonMatchDeltaR_.push_back(coll.getParameter<double>("matchDeltaR"));
      stageMuonPlotters_.emplace_back(pset, name, name, true);
    }
  }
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
  for (auto& plotter : stageMuonPlotters_)
    plotter.beginRun(iBooker, iRun, iSetup);
}

void HLTMuonMatchAndPlotTnPContainer::endRun(const edm::Run& iRun, const edm::EventSetup& iSetup) {
  for (auto& plotter : plotters_)
    plotter.endRun(iRun, iSetup);
  for (auto& plotter : stageMuonPlotters_)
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

  for (size_t i = 0; i < stageMuonPlotters_.size(); ++i) {
    Handle<MuonCollection> hltMuons;
    iEvent.getByToken(stageMuonTokens_.at(i), hltMuons);
    if (!hltMuons.isValid()) {
      LogWarning("HLTMuonMatchAndPlotTnP") << "Missing stage muon collection at index " << i;
      continue;
    }
    stageMuonPlotters_.at(i).analyzeHltMuons(
        allMuons, beamSpot, vertices, triggerSummary, triggerResults, trigNames, hltMuons, stageMuonMatchDeltaR_.at(i));
  }
}
