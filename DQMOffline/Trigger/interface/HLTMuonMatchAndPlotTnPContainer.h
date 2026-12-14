#ifndef DQMOffline_Trigger_HLTMuonMatchAndPlotTnPContainer_H
#define DQMOffline_Trigger_HLTMuonMatchAndPlotTnPContainer_H

#include "FWCore/Framework/interface/Event.h"
#include "FWCore/ParameterSet/interface/ParameterSet.h"
#include "FWCore/Framework/interface/ConsumesCollector.h"
#include "DQMOffline/Trigger/interface/HLTMuonMatchAndPlotTnP.h"
#include "DataFormats/HLTReco/interface/TriggerEvent.h"
#include "DataFormats/Common/interface/TriggerResults.h"
#include "DataFormats/MuonReco/interface/Muon.h"
#include "DataFormats/MuonReco/interface/MuonFwd.h"
#include "DataFormats/VertexReco/interface/Vertex.h"
#include "DataFormats/VertexReco/interface/VertexFwd.h"
#include "DataFormats/BeamSpot/interface/BeamSpot.h"

#include <string>
#include <utility>
#include <vector>

class HLTMuonMatchAndPlotTnPContainer {
public:
  typedef dqm::legacy::DQMStore DQMStore;

  HLTMuonMatchAndPlotTnPContainer(edm::ConsumesCollector &&, const edm::ParameterSet &);
  ~HLTMuonMatchAndPlotTnPContainer() {
    plotters_.clear();
    stageMuonPlotters_.clear();
  }

  void addPlotter(const edm::ParameterSet &, std::string, std::string, bool);
  void beginRun(DQMStore::IBooker &, const edm::Run &, const edm::EventSetup &);
  void analyze(const edm::Event &, const edm::EventSetup &);
  void endRun(const edm::Run &, const edm::EventSetup &);

private:
  std::vector<HLTMuonMatchAndPlotTnP> plotters_;
  std::vector<HLTMuonMatchAndPlotTnP> stageMuonPlotters_;
  std::vector<edm::EDGetTokenT<reco::MuonCollection>> stageMuonTokens_;
  std::vector<double> stageMuonMatchDeltaR_;

  edm::EDGetTokenT<reco::BeamSpot> bsToken_;
  edm::EDGetTokenT<reco::MuonCollection> muonToken_;
  edm::EDGetTokenT<reco::VertexCollection> pvToken_;
  edm::EDGetTokenT<trigger::TriggerEvent> trigSummaryToken_;
  edm::EDGetTokenT<edm::TriggerResults> trigResultsToken_;
};

#endif
