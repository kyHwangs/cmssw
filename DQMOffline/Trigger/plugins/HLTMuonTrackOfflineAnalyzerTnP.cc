#include "DQMServices/Core/interface/DQMEDAnalyzer.h"
#include "DQMServices/Core/interface/DQMStore.h"
#include "DataFormats/BeamSpot/interface/BeamSpot.h"
#include "DataFormats/Common/interface/Handle.h"
#include "DataFormats/Common/interface/TriggerResults.h"
#include "DataFormats/HLTReco/interface/TriggerEvent.h"
#include "DataFormats/Math/interface/deltaR.h"
#include "DataFormats/MuonReco/interface/Muon.h"
#include "DataFormats/MuonReco/interface/MuonFwd.h"
#include "DataFormats/MuonReco/interface/MuonSelectors.h"
#include "DataFormats/TrackReco/interface/Track.h"
#include "DataFormats/TrackReco/interface/TrackFwd.h"
#include "DataFormats/VertexReco/interface/Vertex.h"
#include "DataFormats/VertexReco/interface/VertexFwd.h"
#include "FWCore/Common/interface/TriggerNames.h"
#include "FWCore/Framework/interface/Event.h"
#include "FWCore/Framework/interface/MakerMacros.h"
#include "FWCore/MessageLogger/interface/MessageLogger.h"
#include "FWCore/ParameterSet/interface/ConfigurationDescriptions.h"
#include "FWCore/ParameterSet/interface/ParameterSet.h"
#include "FWCore/ParameterSet/interface/ParameterSetDescription.h"

#include <cmath>
#include <map>
#include <string>
#include <vector>

class HLTMuonTrackOfflineAnalyzerTnP : public DQMEDAnalyzer {
public:
  explicit HLTMuonTrackOfflineAnalyzerTnP(const edm::ParameterSet &);
  static void fillDescriptions(edm::ConfigurationDescriptions &);

private:
  void bookHistograms(DQMStore::IBooker &, edm::Run const &, edm::EventSetup const &) override;
  void analyze(const edm::Event &, const edm::EventSetup &) override;

  struct CollectionPlots {
    std::string name;
    double matchDeltaR = 0.1;
    double matchRelPt = -1.;
    edm::EDGetTokenT<reco::TrackCollection> token;
    std::map<std::string, dqm::reco::MonitorElement *> hists;
  };

  bool isTightMuonID(const reco::Muon &, const reco::VertexCollection &) const;
  bool isTightPFIsolation(const reco::Muon &) const;
  bool passTagFilterMatching(const reco::Muon &, const trigger::TriggerEvent &) const;
  bool passTagTrigger(const edm::TriggerResults &, const edm::TriggerNames &) const;
  bool isTagMuon(const reco::Muon &,
                 const reco::VertexCollection &,
                 const trigger::TriggerEvent &,
                 const edm::TriggerResults &,
                 const edm::TriggerNames &) const;
  bool isProbeMuon(const reco::Muon &, const reco::VertexCollection &) const;
  bool passesTrackMatch(const reco::Track &, const reco::Muon &, double, double) const;
  bool hasMatch(const reco::TrackCollection &,
                const reco::Muon &,
                double matchDeltaR,
                double matchRelPt,
                std::vector<int> &used) const;
  void book1D(DQMStore::IBooker &, CollectionPlots &, const std::string &name, const std::string &binningType);
  bool fillEdges(size_t &nBins, float *&edges, const std::vector<double> &binning) const;
  void loadBinParams(const edm::ParameterSet &);

  const std::string folderName_;
  const std::string hltProcessName_;
  const double probeMaxEta_;
  const double efficiencyProbeMinPt_;

  const edm::EDGetTokenT<reco::MuonCollection> recoMuonToken_;
  const edm::EDGetTokenT<reco::BeamSpot> beamSpotToken_;
  const edm::EDGetTokenT<reco::VertexCollection> pvToken_;
  const edm::EDGetTokenT<trigger::TriggerEvent> trigSummaryToken_;
  const edm::EDGetTokenT<edm::TriggerResults> trigResultsToken_;

  const double tagMinPt_;
  const std::vector<std::string> tagTriggers_;
  const std::vector<std::string> tagFilterSubstrings_;
  const double tagMatchDeltaR_;
  const bool requireTightID_;
  const bool requireTightPFIso_;
  const double pfIsoCut_;
  const double pairMassMin_;
  const double pairMassMax_;
  const bool requireOppositeCharge_;

  std::map<std::string, std::vector<double>> binParams_;
  std::vector<CollectionPlots> collections_;
};

HLTMuonTrackOfflineAnalyzerTnP::HLTMuonTrackOfflineAnalyzerTnP(const edm::ParameterSet &iConfig)
    : folderName_(iConfig.getParameter<std::string>("folderName")),
      hltProcessName_(iConfig.getParameter<std::string>("hltProcessName")),
      probeMaxEta_(iConfig.getParameter<double>("probeMaxEta")),
      efficiencyProbeMinPt_(iConfig.getParameter<double>("efficiencyProbeMinPt")),
      recoMuonToken_(consumes<reco::MuonCollection>(
          iConfig.getParameter<edm::ParameterSet>("inputTags").getParameter<edm::InputTag>("recoMuon"))),
      beamSpotToken_(consumes<reco::BeamSpot>(
          iConfig.getParameter<edm::ParameterSet>("inputTags").getParameter<edm::InputTag>("beamSpot"))),
      pvToken_(consumes<reco::VertexCollection>(
          iConfig.getParameter<edm::ParameterSet>("inputTags").getParameter<edm::InputTag>("offlinePVs"))),
      trigSummaryToken_([&]() {
        const auto tags = iConfig.getParameter<edm::ParameterSet>("inputTags");
        auto sumTag = tags.getParameter<edm::InputTag>("triggerSummary");
        return consumes<trigger::TriggerEvent>(
            edm::InputTag(sumTag.label(), sumTag.instance(), hltProcessName_));
      }()),
      trigResultsToken_([&]() {
        const auto tags = iConfig.getParameter<edm::ParameterSet>("inputTags");
        auto resTag = tags.getParameter<edm::InputTag>("triggerResults");
        return consumes<edm::TriggerResults>(
            edm::InputTag(resTag.label(), resTag.instance(), hltProcessName_));
      }()),
      tagMinPt_(iConfig.getParameter<edm::ParameterSet>("tnpParams").getUntrackedParameter<double>("tagMinPt")),
      tagTriggers_(
          iConfig.getParameter<edm::ParameterSet>("tnpParams").getUntrackedParameter<std::vector<std::string>>("tagTriggers")),
      tagFilterSubstrings_(iConfig.getParameter<edm::ParameterSet>("tnpParams")
                               .getUntrackedParameter<std::vector<std::string>>("tagFilterSubstrings")),
      tagMatchDeltaR_(
          iConfig.getParameter<edm::ParameterSet>("tnpParams").getUntrackedParameter<double>("tagMatchDeltaR")),
      requireTightID_(
          iConfig.getParameter<edm::ParameterSet>("tnpParams").getUntrackedParameter<bool>("requireTightID")),
      requireTightPFIso_(
          iConfig.getParameter<edm::ParameterSet>("tnpParams").getUntrackedParameter<bool>("requireTightPFIso")),
      pfIsoCut_(iConfig.getParameter<edm::ParameterSet>("tnpParams").getUntrackedParameter<double>("pfIsoCut")),
      pairMassMin_(
          iConfig.getParameter<edm::ParameterSet>("tnpParams").getUntrackedParameter<double>("pairMassMin")),
      pairMassMax_(
          iConfig.getParameter<edm::ParameterSet>("tnpParams").getUntrackedParameter<double>("pairMassMax")),
      requireOppositeCharge_(iConfig.getParameter<edm::ParameterSet>("tnpParams")
                                 .getUntrackedParameter<bool>("requireOppositeCharge")) {
  loadBinParams(iConfig);

  const auto &colls = iConfig.getParameter<std::vector<edm::ParameterSet>>("collections");
  collections_.reserve(colls.size());
  for (auto const &coll : colls) {
    CollectionPlots plots;
    plots.name = coll.getParameter<std::string>("name");
    plots.token = mayConsume<reco::TrackCollection>(coll.getParameter<edm::InputTag>("src"));
    plots.matchDeltaR = coll.getParameter<double>("matchDeltaR");
    plots.matchRelPt = coll.getParameter<double>("matchRelPt");
    collections_.push_back(std::move(plots));
  }
}

void HLTMuonTrackOfflineAnalyzerTnP::loadBinParams(const edm::ParameterSet &iConfig) {
  edm::ParameterSet binPset;
  if (iConfig.existsAs<edm::ParameterSet>("binParams", false)) {
    binPset = iConfig.getUntrackedParameterSet("binParams");
  } else if (iConfig.existsAs<edm::ParameterSet>("binParams", true)) {
    binPset = iConfig.getParameterSet("binParams");
  }
  for (auto const &name : binPset.getParameterNames()) {
    if (binPset.existsAs<std::vector<double>>(name, false)) {
      binParams_[name] = binPset.getUntrackedParameter<std::vector<double>>(name);
    } else if (binPset.existsAs<std::vector<double>>(name, true)) {
      binParams_[name] = binPset.getParameter<std::vector<double>>(name);
    }
  }
}

void HLTMuonTrackOfflineAnalyzerTnP::fillDescriptions(edm::ConfigurationDescriptions &descriptions) {
  edm::ParameterSetDescription desc;
  desc.add<std::string>("folderName", "HLT/Muon/DistributionsTnP");
  desc.add<std::string>("hltProcessName", "HLT");
  desc.add<double>("probeMaxEta", 2.4);
  desc.add<double>("efficiencyProbeMinPt", 26.0);

  edm::ParameterSetDescription inputTags;
  inputTags.add<edm::InputTag>("recoMuon", edm::InputTag("muons"));
  inputTags.add<edm::InputTag>("beamSpot", edm::InputTag("offlineBeamSpot"));
  inputTags.add<edm::InputTag>("offlinePVs", edm::InputTag("offlinePrimaryVertices"));
  inputTags.add<edm::InputTag>("triggerSummary", edm::InputTag("hltTriggerSummaryAOD"));
  inputTags.add<edm::InputTag>("triggerResults", edm::InputTag("TriggerResults"));
  desc.add<edm::ParameterSetDescription>("inputTags", inputTags);

  edm::ParameterSetDescription tnp;
  tnp.addUntracked<double>("tagMinPt", 27.0);
  tnp.addUntracked<std::vector<std::string>>("tagTriggers", {});
  tnp.addUntracked<std::vector<std::string>>("tagFilterSubstrings", {"IsoMu24"});
  tnp.addUntracked<double>("tagMatchDeltaR", 0.1);
  tnp.addUntracked<bool>("requireTightID", true);
  tnp.addUntracked<bool>("requireTightPFIso", true);
  tnp.addUntracked<double>("pfIsoCut", 0.15);
  tnp.addUntracked<double>("pairMassMin", 81.0);
  tnp.addUntracked<double>("pairMassMax", 101.0);
  tnp.addUntracked<bool>("requireOppositeCharge", true);
  tnp.setAllowAnything();
  desc.add<edm::ParameterSetDescription>("tnpParams", tnp);

  edm::ParameterSetDescription bins;
  bins.setAllowAnything();
  desc.addUntracked<edm::ParameterSetDescription>("binParams", bins);

  edm::ParameterSetDescription collDesc;
  collDesc.add<std::string>("name");
  collDesc.add<edm::InputTag>("src");
  collDesc.add<double>("matchDeltaR", 0.1);
  collDesc.add<double>("matchRelPt", -1.);
  desc.addVPSet("collections", collDesc, {});

  descriptions.add("hltMuonTrackOfflineAnalyzerTnP", desc);
}

bool HLTMuonTrackOfflineAnalyzerTnP::fillEdges(size_t &nBins, float *&edges, const std::vector<double> &binning) const {
  if (binning.size() < 3) {
    return false;
  }
  if (binning.size() == 3) {
    nBins = static_cast<size_t>(binning[0]);
    edges = new float[nBins + 1];
    const double min = binning[1];
    const double binwidth = (binning[2] - binning[1]) / nBins;
    for (size_t i = 0; i <= nBins; ++i) {
      edges[i] = min + (binwidth * i);
    }
  } else {
    nBins = binning.size() - 1;
    edges = new float[nBins + 1];
    for (size_t i = 0; i <= nBins; ++i) {
      edges[i] = binning[i];
    }
  }
  return true;
}

void HLTMuonTrackOfflineAnalyzerTnP::book1D(DQMStore::IBooker &iBooker,
                                            CollectionPlots &coll,
                                            const std::string &name,
                                            const std::string &binningType) {
  auto it = binParams_.find(binningType);
  if (it == binParams_.end()) {
    edm::LogWarning("HLTMuonTrackOfflineAnalyzerTnP") << "Missing binParams." << binningType;
    return;
  }
  size_t nBins = 0;
  float *edges = nullptr;
  if (!fillEdges(nBins, edges, it->second)) {
    return;
  }
  coll.hists[name] = iBooker.book1D(name, "", nBins, edges);
  if (coll.hists[name]->getTH1F()->GetSumw2N()) {
    coll.hists[name]->enableSumw2();
  }
  delete[] edges;
}

bool HLTMuonTrackOfflineAnalyzerTnP::isTightMuonID(const reco::Muon &muon,
                                                   const reco::VertexCollection &vertices) const {
  if (vertices.empty()) {
    return false;
  }
  return muon::isTightMuon(muon, vertices.front());
}

bool HLTMuonTrackOfflineAnalyzerTnP::isTightPFIsolation(const reco::Muon &muon) const {
  const reco::MuonPFIsolation pfIso = muon.pfIsolationR04();
  const double iso = (pfIso.sumChargedHadronPt +
                      std::max(0., pfIso.sumNeutralHadronEt + pfIso.sumPhotonEt - 0.5 * pfIso.sumPUPt)) /
                     muon.pt();
  return iso < pfIsoCut_;
}

bool HLTMuonTrackOfflineAnalyzerTnP::passTagFilterMatching(const reco::Muon &muon,
                                                           const trigger::TriggerEvent &triggerSummary) const {
  const trigger::TriggerObjectCollection &allTriggerObjects = triggerSummary.getObjects();
  trigger::TriggerObjectCollection hltMuons;
  for (size_t i = 0; i < triggerSummary.sizeFilters(); ++i) {
    const std::string filterLabel = triggerSummary.filterTag(i).label();
    for (auto const &sub : tagFilterSubstrings_) {
      if (filterLabel.find(sub) == std::string::npos) {
        continue;
      }
      const trigger::Keys &keys = triggerSummary.filterKeys(i);
      for (auto key : keys) {
        if (key < allTriggerObjects.size()) {
          hltMuons.push_back(allTriggerObjects[key]);
        }
      }
    }
  }
  for (auto const &hltMuon : hltMuons) {
    if (reco::deltaR(muon.eta(), muon.phi(), hltMuon.eta(), hltMuon.phi()) < tagMatchDeltaR_) {
      return true;
    }
  }
  return false;
}

bool HLTMuonTrackOfflineAnalyzerTnP::passTagTrigger(const edm::TriggerResults &triggerResults,
                                                    const edm::TriggerNames &trigNames) const {
  if (tagTriggers_.empty()) {
    return true;
  }
  for (unsigned int i = 0; i < triggerResults.size(); ++i) {
    if (!triggerResults.accept(i)) {
      continue;
    }
    const std::string &name = trigNames.triggerName(i);
    for (auto const &tag : tagTriggers_) {
      if (name.find(tag) != std::string::npos) {
        return true;
      }
    }
  }
  return false;
}

bool HLTMuonTrackOfflineAnalyzerTnP::isTagMuon(const reco::Muon &muon,
                                               const reco::VertexCollection &vertices,
                                               const trigger::TriggerEvent &triggerSummary,
                                               const edm::TriggerResults &triggerResults,
                                               const edm::TriggerNames &trigNames) const {
  if (muon.pt() <= tagMinPt_) {
    return false;
  }
  if (std::abs(muon.eta()) > probeMaxEta_) {
    return false;
  }
  if (requireTightID_ && !isTightMuonID(muon, vertices)) {
    return false;
  }
  if (requireTightPFIso_ && !isTightPFIsolation(muon)) {
    return false;
  }
  if (!passTagTrigger(triggerResults, trigNames)) {
    return false;
  }
  return passTagFilterMatching(muon, triggerSummary);
}

bool HLTMuonTrackOfflineAnalyzerTnP::isProbeMuon(const reco::Muon &muon,
                                                 const reco::VertexCollection &vertices) const {
  if (std::abs(muon.eta()) > probeMaxEta_) {
    return false;
  }
  if (requireTightID_ && !isTightMuonID(muon, vertices)) {
    return false;
  }
  if (requireTightPFIso_ && !isTightPFIsolation(muon)) {
    return false;
  }
  return true;
}

bool HLTMuonTrackOfflineAnalyzerTnP::passesTrackMatch(const reco::Track &trk,
                                                      const reco::Muon &probe,
                                                      double maxDeltaR,
                                                      double maxRelPt) const {
  if (reco::deltaR(trk.eta(), trk.phi(), probe.eta(), probe.phi()) >= maxDeltaR) {
    return false;
  }
  if (maxRelPt > 0.) {
    if (probe.pt() <= 0.) {
      return false;
    }
    if (std::abs(trk.pt() - probe.pt()) / probe.pt() >= maxRelPt) {
      return false;
    }
  }
  return true;
}

bool HLTMuonTrackOfflineAnalyzerTnP::hasMatch(const reco::TrackCollection &tracks,
                                              const reco::Muon &probe,
                                              double matchDeltaR,
                                              double matchRelPt,
                                              std::vector<int> &used) const {
  int bestIdx = -1;
  double bestDR = matchDeltaR;
  for (size_t i = 0; i < tracks.size(); ++i) {
    if (used[i]) {
      continue;
    }
    auto const &trk = tracks[i];
    if (!passesTrackMatch(trk, probe, matchDeltaR, matchRelPt)) {
      continue;
    }
    const double dR = reco::deltaR(trk.eta(), trk.phi(), probe.eta(), probe.phi());
    if (dR < bestDR) {
      bestDR = dR;
      bestIdx = static_cast<int>(i);
    }
  }
  if (bestIdx < 0) {
    return false;
  }
  used[bestIdx] = 1;
  return true;
}

void HLTMuonTrackOfflineAnalyzerTnP::bookHistograms(DQMStore::IBooker &iBooker,
                                                    edm::Run const &,
                                                    edm::EventSetup const &) {
  static const std::string suffixes[2] = {"denom", "numer"};
  for (auto &coll : collections_) {
    iBooker.setCurrentFolder(folderName_ + "/" + coll.name);
    for (auto const &suffix : suffixes) {
      book1D(iBooker, coll, "efficiencyPtTnP_" + suffix, "pt");
      book1D(iBooker, coll, "efficiencyEtaTnP_" + suffix, "etaFine");
      book1D(iBooker, coll, "efficiencyPhiTnP_" + suffix, "phi");
      book1D(iBooker, coll, "efficiencyNVertexTnP_" + suffix, "NVertex");
      book1D(iBooker, coll, "efficiencyChargeTnP_" + suffix, "charge");
      book1D(iBooker, coll, "efficiencyZ0TnP_" + suffix, "z0");
    }
  }
}

void HLTMuonTrackOfflineAnalyzerTnP::analyze(const edm::Event &iEvent, const edm::EventSetup &) {
  edm::Handle<reco::MuonCollection> recoMuons;
  iEvent.getByToken(recoMuonToken_, recoMuons);
  edm::Handle<reco::BeamSpot> beamSpot;
  iEvent.getByToken(beamSpotToken_, beamSpot);
  edm::Handle<reco::VertexCollection> vertices;
  iEvent.getByToken(pvToken_, vertices);
  edm::Handle<trigger::TriggerEvent> triggerSummary;
  iEvent.getByToken(trigSummaryToken_, triggerSummary);
  edm::Handle<edm::TriggerResults> triggerResults;
  iEvent.getByToken(trigResultsToken_, triggerResults);

  if (!recoMuons.isValid() || !beamSpot.isValid() || !vertices.isValid() || !triggerSummary.isValid() ||
      !triggerResults.isValid()) {
    edm::LogWarning("HLTMuonTrackOfflineAnalyzerTnP") << "Missing TnP input collection(s)";
    return;
  }

  const edm::TriggerNames &trigNames = iEvent.triggerNames(*triggerResults);

  std::vector<edm::Handle<reco::TrackCollection>> trackHandles(collections_.size());
  std::vector<std::vector<int>> used(collections_.size());
  for (size_t ic = 0; ic < collections_.size(); ++ic) {
    iEvent.getByToken(collections_[ic].token, trackHandles[ic]);
    if (trackHandles[ic].isValid()) {
      used[ic].assign(trackHandles[ic]->size(), 0);
    }
  }

  for (size_t i = 0; i < recoMuons->size(); ++i) {
    auto const &tagCandidate = recoMuons->at(i);
    if (!isTagMuon(tagCandidate, *vertices, *triggerSummary, *triggerResults, trigNames)) {
      continue;
    }

    for (size_t j = 0; j < recoMuons->size(); ++j) {
      if (i == j) {
        continue;
      }
      auto const &probeCandidate = recoMuons->at(j);
      if (!isProbeMuon(probeCandidate, *vertices)) {
        continue;
      }
      if (requireOppositeCharge_ && tagCandidate.charge() * probeCandidate.charge() > 0) {
        continue;
      }
      const double mass = (tagCandidate.p4() + probeCandidate.p4()).mass();
      if (mass < pairMassMin_ || mass > pairMassMax_) {
        continue;
      }

      const reco::Track *track = nullptr;
      if (probeCandidate.isTrackerMuon() || probeCandidate.isGlobalMuon()) {
        track = &*probeCandidate.innerTrack();
      } else if (probeCandidate.isStandAloneMuon()) {
        track = &*probeCandidate.outerTrack();
      }

      for (size_t ic = 0; ic < collections_.size(); ++ic) {
        auto &coll = collections_[ic];
        if (!trackHandles[ic].isValid()) {
          continue;
        }

        coll.hists["efficiencyPtTnP_denom"]->Fill(probeCandidate.pt());
        if (probeCandidate.pt() > efficiencyProbeMinPt_) {
          coll.hists["efficiencyEtaTnP_denom"]->Fill(probeCandidate.eta());
          coll.hists["efficiencyPhiTnP_denom"]->Fill(probeCandidate.phi());
          if (track) {
            coll.hists["efficiencyChargeTnP_denom"]->Fill(probeCandidate.charge());
            coll.hists["efficiencyNVertexTnP_denom"]->Fill(vertices->size());
            coll.hists["efficiencyZ0TnP_denom"]->Fill(track->dz(beamSpot->position()));
          }
        }

        if (!hasMatch(*trackHandles[ic], probeCandidate, coll.matchDeltaR, coll.matchRelPt, used[ic])) {
          continue;
        }

        coll.hists["efficiencyPtTnP_numer"]->Fill(probeCandidate.pt());
        if (probeCandidate.pt() > efficiencyProbeMinPt_) {
          coll.hists["efficiencyEtaTnP_numer"]->Fill(probeCandidate.eta());
          coll.hists["efficiencyPhiTnP_numer"]->Fill(probeCandidate.phi());
          if (track) {
            coll.hists["efficiencyChargeTnP_numer"]->Fill(probeCandidate.charge());
            coll.hists["efficiencyNVertexTnP_numer"]->Fill(vertices->size());
            coll.hists["efficiencyZ0TnP_numer"]->Fill(track->dz(beamSpot->position()));
          }
        }
      }
    }
  }
}

DEFINE_FWK_MODULE(HLTMuonTrackOfflineAnalyzerTnP);
