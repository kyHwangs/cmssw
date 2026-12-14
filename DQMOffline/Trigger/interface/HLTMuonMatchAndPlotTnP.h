#ifndef DQMOffline_Trigger_HLTMuonMatchAndPlotTnP_H
#define DQMOffline_Trigger_HLTMuonMatchAndPlotTnP_H

#include "FWCore/Common/interface/TriggerNames.h"
#include "FWCore/Framework/interface/Event.h"
#include "FWCore/ParameterSet/interface/ParameterSet.h"
#include "FWCore/Utilities/interface/InputTag.h"
#include "DataFormats/Common/interface/Handle.h"
#include "DQMServices/Core/interface/DQMStore.h"
#include "DataFormats/HLTReco/interface/TriggerEvent.h"
#include "DataFormats/Common/interface/TriggerResults.h"
#include "DataFormats/MuonReco/interface/Muon.h"
#include "DataFormats/MuonReco/interface/MuonFwd.h"
#include "DataFormats/VertexReco/interface/Vertex.h"
#include "DataFormats/VertexReco/interface/VertexFwd.h"
#include "DataFormats/HLTReco/interface/TriggerObject.h"
#include "DataFormats/BeamSpot/interface/BeamSpot.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

class HLTMuonMatchAndPlotTnP {
public:
  typedef dqm::legacy::DQMStore DQMStore;
  typedef dqm::legacy::MonitorElement MonitorElement;

  HLTMuonMatchAndPlotTnP(const edm::ParameterSet &, std::string, std::string, bool);

  void beginRun(DQMStore::IBooker &, const edm::Run &, const edm::EventSetup &);
  void analyze(edm::Handle<reco::MuonCollection> &,
               edm::Handle<reco::BeamSpot> &,
               edm::Handle<reco::VertexCollection> &,
               edm::Handle<trigger::TriggerEvent> &,
               edm::Handle<edm::TriggerResults> &,
               const edm::TriggerNames &);
  void analyzeHltMuons(edm::Handle<reco::MuonCollection> &,
                       edm::Handle<reco::BeamSpot> &,
                       edm::Handle<reco::VertexCollection> &,
                       edm::Handle<trigger::TriggerEvent> &,
                       edm::Handle<edm::TriggerResults> &,
                       const edm::TriggerNames &,
                       edm::Handle<reco::MuonCollection> &,
                       double matchDeltaR);
  void endRun(const edm::Run &, const edm::EventSetup &);

private:
  static constexpr double kNoMatch = 999.;
  static const std::string kEffSuffixes[2];

  bool fillEdges(size_t &nBins, float *&edges, const std::vector<double> &binning);
  template <class T>
  void fillMapFromPSet(std::map<std::string, T> &, const edm::ParameterSet &, const std::string &);
  template <class T1, class T2>
  std::vector<size_t> matchByDeltaR(const std::vector<T1> &, const std::vector<T2> &, double maxDeltaR);

  void book1D(DQMStore::IBooker &, std::string, const std::string &, std::string);
  reco::MuonCollection selectedMuons(const reco::MuonCollection &);
  trigger::TriggerObjectCollection selectedTriggerObjects(const trigger::TriggerObjectCollection &,
                                                          const trigger::TriggerEvent &) const;
  bool isTagMuon(const reco::Muon &,
                 const reco::VertexCollection &,
                 const trigger::TriggerEvent &,
                 const edm::TriggerResults &,
                 const edm::TriggerNames &) const;
  bool isProbeMuon(const reco::Muon &, const reco::VertexCollection &) const;
  bool isTightMuonID(const reco::Muon &, const reco::VertexCollection &) const;
  bool isTightPFIsolation(const reco::Muon &) const;
  bool passTagFilterMatching(const reco::Muon &, const trigger::TriggerEvent &) const;
  bool passTagTrigger(const edm::TriggerResults &, const edm::TriggerNames &) const;
  double calculateInvariantMass(const reco::Muon &, const reco::Muon &) const;
  double probeMinPt() const;
  void fillTnPEfficiency(reco::MuonCollection &,
                         const std::vector<size_t> &,
                         edm::Handle<reco::BeamSpot> &,
                         edm::Handle<reco::VertexCollection> &,
                         edm::Handle<trigger::TriggerEvent> &,
                         edm::Handle<edm::TriggerResults> &,
                         const edm::TriggerNames &);

  std::string hltProcessName_;
  std::string destination_;
  std::map<std::string, std::vector<double> > binParams_;
  std::map<std::string, double> plotCuts_;
  edm::ParameterSet targetParams_;

  std::string triggerLevel_;
  std::string hltPath_;
  std::string moduleLabel_;
  bool isLastFilter_;
  std::map<std::string, MonitorElement *> hists_;

  double targetMuonEtaMax_;
  double triggerEtaMaxCut_;
  double triggerEtaMinCut_;

  double tagMinPt_;
  std::vector<std::string> tagTriggers_;
  std::vector<std::string> tagFilterSubstrings_;
  double tagMatchDeltaR_;
  bool requireTightID_;
  bool requireTightPFIso_;
  double pfIsoCut_;
  double pairMassMin_;
  double pairMassMax_;
  bool requireOppositeCharge_;
  std::vector<std::pair<std::string, double> > probePtCuts_;
};

#endif
