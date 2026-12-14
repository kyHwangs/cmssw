#include "DQMOffline/Trigger/interface/HLTMuonMatchAndPlotTnP.h"

#include "FWCore/MessageLogger/interface/MessageLogger.h"
#include "DataFormats/MuonReco/interface/MuonSelectors.h"
#include "DataFormats/Math/interface/deltaR.h"
#include "TPRegexp.h"

#include <cmath>

using namespace std;
using namespace edm;
using namespace reco;
using namespace trigger;

const string HLTMuonMatchAndPlotTnP::kEffSuffixes[2] = {"denom", "numer"};

HLTMuonMatchAndPlotTnP::HLTMuonMatchAndPlotTnP(const ParameterSet& pset,
                                               string hltPath,
                                               string moduleLabel,
                                               bool islastfilter)
    : hltProcessName_(pset.getParameter<string>("hltProcessName")),
      destination_(pset.getUntrackedParameter<string>("destination")),
      targetParams_(pset.getParameter<ParameterSet>("targetParams")),
      hltPath_(std::move(hltPath)),
      moduleLabel_(std::move(moduleLabel)),
      isLastFilter_(islastfilter),
      targetMuonEtaMax_(targetParams_.getUntrackedParameter<double>("recoMaxEtaCut", 0.)),
      triggerEtaMaxCut_(targetParams_.getUntrackedParameter<double>("hltMaxEtaCut", 0.)),
      triggerEtaMinCut_(targetParams_.getUntrackedParameter<double>("hltMinEtaCut", 0.)) {
  fillMapFromPSet(binParams_, pset, "binParams");
  fillMapFromPSet(plotCuts_, pset, "plotCuts");

  const ParameterSet tnp = pset.getParameter<ParameterSet>("tnpParams");
  tagMinPt_ = tnp.getUntrackedParameter<double>("tagMinPt");
  tagTriggers_ = tnp.getUntrackedParameter<vector<string>>("tagTriggers");
  tagFilterSubstrings_ = tnp.getUntrackedParameter<vector<string>>("tagFilterSubstrings");
  tagMatchDeltaR_ = tnp.getUntrackedParameter<double>("tagMatchDeltaR");
  requireTightID_ = tnp.getUntrackedParameter<bool>("requireTightID");
  requireTightPFIso_ = tnp.getUntrackedParameter<bool>("requireTightPFIso");
  pfIsoCut_ = tnp.getUntrackedParameter<double>("pfIsoCut");
  pairMassMin_ = tnp.getUntrackedParameter<double>("pairMassMin");
  pairMassMax_ = tnp.getUntrackedParameter<double>("pairMassMax");
  requireOppositeCharge_ = tnp.getUntrackedParameter<bool>("requireOppositeCharge");
  const vector<ParameterSet> cuts = tnp.getParameter<vector<ParameterSet>>("probePtCuts");
  probePtCuts_.reserve(cuts.size());
  for (auto const& cut : cuts) {
    probePtCuts_.emplace_back(cut.getParameter<string>("pattern"), cut.getParameter<double>("minPt"));
  }

  triggerLevel_ = "L3";
  TPRegexp levelRegexp("L[1-3]");
  TObjArray* levelArray = levelRegexp.MatchS(moduleLabel_);
  if (levelArray->GetEntriesFast() > 0) {
    triggerLevel_ = static_cast<const char*>(((TObjString*)levelArray->At(0))->GetString());
  }
  delete levelArray;
}

void HLTMuonMatchAndPlotTnP::beginRun(DQMStore::IBooker& iBooker, const edm::Run&, const edm::EventSetup&) {
  string baseDir = destination_;
  if (baseDir[baseDir.size() - 1] != '/')
    baseDir += '/';

  string pathSansSuffix = hltPath_;
  if (hltPath_.rfind("_v") < hltPath_.length())
    pathSansSuffix = hltPath_.substr(0, hltPath_.rfind("_v"));

  for (const auto& suffix : kEffSuffixes) {
    if (isLastFilter_)
      iBooker.setCurrentFolder(baseDir + pathSansSuffix);
    else
      iBooker.setCurrentFolder(baseDir + pathSansSuffix + "/" + moduleLabel_);

    book1D(iBooker, "efficiencyEtaTnP_" + suffix, "etaFine", ";#eta;");
    book1D(iBooker, "efficiencyPtTnP_" + suffix, "pt", ";p_{T};");
    book1D(iBooker, "efficiencyPhiTnP_" + suffix, "phi", ";#phi;");
    book1D(iBooker, "efficiencyNVertexTnP_" + suffix, "NVertex", ";NVertex;");
    book1D(iBooker, "efficiencyChargeTnP_" + suffix, "charge", ";charge;");
    book1D(iBooker, "efficiencyZ0TnP_" + suffix, "z0", ";z0;");
  }
}

void HLTMuonMatchAndPlotTnP::endRun(const edm::Run&, const edm::EventSetup&) {}

void HLTMuonMatchAndPlotTnP::analyze(Handle<MuonCollection>& allMuons,
                                     Handle<BeamSpot>& beamSpot,
                                     Handle<VertexCollection>& vertices,
                                     Handle<TriggerEvent>& triggerSummary,
                                     Handle<TriggerResults>& triggerResults,
                                     const edm::TriggerNames& trigNames) {
  MuonCollection targetMuons = selectedMuons(*allMuons);
  const TriggerObjectCollection& allTriggerObjects = triggerSummary->getObjects();
  TriggerObjectCollection hltMuons = selectedTriggerObjects(allTriggerObjects, *triggerSummary);
  vector<size_t> matches = matchByDeltaR(targetMuons, hltMuons, plotCuts_[triggerLevel_ + "DeltaR"]);
  fillTnPEfficiency(targetMuons, matches, beamSpot, vertices, triggerSummary, triggerResults, trigNames);
}

void HLTMuonMatchAndPlotTnP::analyzeHltMuons(Handle<MuonCollection>& allMuons,
                                             Handle<BeamSpot>& beamSpot,
                                             Handle<VertexCollection>& vertices,
                                             Handle<TriggerEvent>& triggerSummary,
                                             Handle<TriggerResults>& triggerResults,
                                             const edm::TriggerNames& trigNames,
                                             Handle<MuonCollection>& hltMuons,
                                             double matchDeltaR) {
  MuonCollection targetMuons = selectedMuons(*allMuons);
  vector<size_t> matches = matchByDeltaR(targetMuons, *hltMuons, matchDeltaR);
  fillTnPEfficiency(targetMuons, matches, beamSpot, vertices, triggerSummary, triggerResults, trigNames);
}

void HLTMuonMatchAndPlotTnP::fillTnPEfficiency(MuonCollection& targetMuons,
                                               const vector<size_t>& matches,
                                               Handle<BeamSpot>& beamSpot,
                                               Handle<VertexCollection>& vertices,
                                               Handle<TriggerEvent>& triggerSummary,
                                               Handle<TriggerResults>& triggerResults,
                                               const edm::TriggerNames& trigNames) {
  for (size_t i = 0; i < targetMuons.size(); ++i) {
    Muon& tagCandidate = targetMuons[i];
    if (!isTagMuon(tagCandidate, *vertices, *triggerSummary, *triggerResults, trigNames))
      continue;

    for (size_t j = 0; j < targetMuons.size(); ++j) {
      if (i == j)
        continue;

      Muon& probeCandidate = targetMuons[j];
      if (!isProbeMuon(probeCandidate, *vertices))
        continue;
      if (requireOppositeCharge_ && tagCandidate.charge() * probeCandidate.charge() > 0)
        continue;

      double invMass = calculateInvariantMass(tagCandidate, probeCandidate);
      if (invMass < pairMassMin_ || invMass > pairMassMax_)
        continue;

      const double pTCutProbe = probeMinPt();
      const Track* track = nullptr;
      if (probeCandidate.isTrackerMuon() || probeCandidate.isGlobalMuon())
        track = &*probeCandidate.innerTrack();
      else if (probeCandidate.isStandAloneMuon())
        track = &*probeCandidate.outerTrack();

      hists_["efficiencyPtTnP_denom"]->Fill(probeCandidate.pt());
      if (probeCandidate.pt() > pTCutProbe) {
        hists_["efficiencyEtaTnP_denom"]->Fill(probeCandidate.eta());
        hists_["efficiencyPhiTnP_denom"]->Fill(probeCandidate.phi());
        if (track) {
          hists_["efficiencyChargeTnP_denom"]->Fill(probeCandidate.charge());
          hists_["efficiencyNVertexTnP_denom"]->Fill(vertices->size());
          hists_["efficiencyZ0TnP_denom"]->Fill(track->dz(beamSpot->position()));
        }
      }

      if (matches[j] == (size_t)(-1))
        continue;

      hists_["efficiencyPtTnP_numer"]->Fill(probeCandidate.pt());
      if (probeCandidate.pt() > pTCutProbe) {
        hists_["efficiencyEtaTnP_numer"]->Fill(probeCandidate.eta());
        hists_["efficiencyPhiTnP_numer"]->Fill(probeCandidate.phi());
        if (track) {
          hists_["efficiencyChargeTnP_numer"]->Fill(probeCandidate.charge());
          hists_["efficiencyZ0TnP_numer"]->Fill(track->dz(beamSpot->position()));
          hists_["efficiencyNVertexTnP_numer"]->Fill(vertices->size());
        }
      }
    }
  }
}

bool HLTMuonMatchAndPlotTnP::isTightMuonID(const reco::Muon& muon, const reco::VertexCollection& vertices) const {
  if (vertices.empty())
    return false;
  return muon::isTightMuon(muon, vertices.front());
}

bool HLTMuonMatchAndPlotTnP::isTightPFIsolation(const reco::Muon& muon) const {
  reco::MuonPFIsolation pfIso = muon.pfIsolationR04();
  double relativeIso =
      (pfIso.sumChargedHadronPt + std::max(0.0, pfIso.sumNeutralHadronEt + pfIso.sumPhotonEt - 0.5 * pfIso.sumPUPt)) /
      muon.pt();
  return relativeIso < pfIsoCut_;
}

bool HLTMuonMatchAndPlotTnP::passTagFilterMatching(const reco::Muon& muon,
                                                   const trigger::TriggerEvent& triggerSummary) const {
  const trigger::TriggerObjectCollection& allTriggerObjects = triggerSummary.getObjects();
  trigger::TriggerObjectCollection hltMuons;
  for (size_t i = 0; i < triggerSummary.sizeFilters(); ++i) {
    std::string filterLabel = triggerSummary.filterTag(i).label();
    for (auto const& tag : tagFilterSubstrings_) {
      if (filterLabel.find(tag) == std::string::npos)
        continue;
      const trigger::Keys& keys = triggerSummary.filterKeys(i);
      for (auto key : keys) {
        if (key < allTriggerObjects.size())
          hltMuons.push_back(allTriggerObjects[key]);
      }
    }
  }
  for (const auto& hltMuon : hltMuons) {
    if (deltaR(muon.eta(), muon.phi(), hltMuon.eta(), hltMuon.phi()) < tagMatchDeltaR_)
      return true;
  }
  return false;
}

bool HLTMuonMatchAndPlotTnP::passTagTrigger(const TriggerResults& triggerResults, const TriggerNames& trigNames) const {
  if (tagTriggers_.empty())
    return true;
  for (unsigned int i = 0; i < triggerResults.size(); ++i) {
    if (!triggerResults.accept(i))
      continue;
    const string& name = trigNames.triggerName(i);
    for (auto const& tag : tagTriggers_) {
      if (name.find(tag) != string::npos)
        return true;
    }
  }
  return false;
}

bool HLTMuonMatchAndPlotTnP::isTagMuon(const reco::Muon& muon,
                                       const reco::VertexCollection& vertices,
                                       const trigger::TriggerEvent& triggerSummary,
                                       const edm::TriggerResults& triggerResults,
                                       const edm::TriggerNames& trigNames) const {
  if (muon.pt() <= tagMinPt_)
    return false;
  if (requireTightID_ && !isTightMuonID(muon, vertices))
    return false;
  if (requireTightPFIso_ && !isTightPFIsolation(muon))
    return false;
  if (!passTagTrigger(triggerResults, trigNames))
    return false;
  return passTagFilterMatching(muon, triggerSummary);
}

bool HLTMuonMatchAndPlotTnP::isProbeMuon(const reco::Muon& muon, const reco::VertexCollection& vertices) const {
  if (requireTightID_ && !isTightMuonID(muon, vertices))
    return false;
  if (requireTightPFIso_ && !isTightPFIsolation(muon))
    return false;
  return true;
}

double HLTMuonMatchAndPlotTnP::calculateInvariantMass(const reco::Muon& muon1, const reco::Muon& muon2) const {
  return (muon1.p4() + muon2.p4()).mass();
}

double HLTMuonMatchAndPlotTnP::probeMinPt() const {
  for (auto const& cut : probePtCuts_) {
    if (hltPath_.find(cut.first) != string::npos)
      return cut.second;
  }
  return 0.;
}

bool HLTMuonMatchAndPlotTnP::fillEdges(size_t& nBins, float*& edges, const vector<double>& binning) {
  if (binning.size() < 3) {
    LogWarning("HLTMuonVal") << "Invalid binning parameters!";
    return false;
  }
  if (binning.size() == 3) {
    nBins = binning[0];
    edges = new float[nBins + 1];
    const double min = binning[1];
    const double binwidth = (binning[2] - binning[1]) / nBins;
    for (size_t i = 0; i <= nBins; i++)
      edges[i] = min + (binwidth * i);
  } else {
    nBins = binning.size() - 1;
    edges = new float[nBins + 1];
    for (size_t i = 0; i <= nBins; i++)
      edges[i] = binning[i];
  }
  return true;
}

template <class T>
void HLTMuonMatchAndPlotTnP::fillMapFromPSet(map<string, T>& m, const ParameterSet& pset, const string& target) {
  ParameterSet targetPset;
  if (pset.existsAs<ParameterSet>(target, true))
    targetPset = pset.getParameterSet(target);
  else if (pset.existsAs<ParameterSet>(target, false))
    targetPset = pset.getUntrackedParameterSet(target);

  vector<string> names = targetPset.getParameterNames();
  for (auto const& name : names) {
    if (targetPset.existsAs<T>(name, true))
      m[name] = targetPset.getParameter<T>(name);
    else if (targetPset.existsAs<T>(name, false))
      m[name] = targetPset.getUntrackedParameter<T>(name);
  }
}

template <class T1, class T2>
vector<size_t> HLTMuonMatchAndPlotTnP::matchByDeltaR(const vector<T1>& collection1,
                                                     const vector<T2>& collection2,
                                                     double maxDeltaR) {
  const size_t n1 = collection1.size();
  const size_t n2 = collection2.size();
  vector<size_t> result(n1, -1);
  for (size_t i = 0; i < n1; i++) {
    for (size_t j = 0; j < n2; j++) {
      if (deltaR(collection1[i], collection2[j]) < maxDeltaR) {
        result[i] = j;
        break;
      }
    }
  }
  return result;
}

MuonCollection HLTMuonMatchAndPlotTnP::selectedMuons(const MuonCollection& allMuons) {
  MuonCollection reducedMuons;
  for (auto const& mu : allMuons) {
    if (fabs(mu.eta()) < targetMuonEtaMax_)
      reducedMuons.push_back(mu);
  }
  return reducedMuons;
}

TriggerObjectCollection HLTMuonMatchAndPlotTnP::selectedTriggerObjects(const TriggerObjectCollection& triggerObjects,
                                                                       const TriggerEvent& triggerSummary) const {
  InputTag filterTag(moduleLabel_, "", hltProcessName_);
  size_t filterIndex = triggerSummary.filterIndex(filterTag);
  TriggerObjectCollection selectedObjects;
  if (filterIndex < triggerSummary.sizeFilters()) {
    const Keys& keys = triggerSummary.filterKeys(filterIndex);
    for (unsigned short key : keys) {
      TriggerObject foundObject = triggerObjects[key];
      if (abs(foundObject.eta()) < triggerEtaMaxCut_ && abs(foundObject.eta()) >= triggerEtaMinCut_)
        selectedObjects.push_back(foundObject);
    }
  }
  return selectedObjects;
}

void HLTMuonMatchAndPlotTnP::book1D(DQMStore::IBooker& iBooker, string name, const string& binningType, string title) {
  size_t nBins;
  float* edges = nullptr;
  if (fillEdges(nBins, edges, binParams_[binningType])) {
    hists_[name] = iBooker.book1D(name, title, nBins, edges);
    if (hists_[name]->getTH1F()->GetSumw2N())
      hists_[name]->enableSumw2();
    delete[] edges;
  }
}
