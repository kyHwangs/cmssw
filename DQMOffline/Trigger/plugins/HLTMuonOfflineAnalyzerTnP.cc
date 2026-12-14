#include "DQMOffline/Trigger/interface/HLTMuonMatchAndPlotTnPContainer.h"
#include "DQMServices/Core/interface/DQMEDAnalyzer.h"
#include "FWCore/Framework/interface/MakerMacros.h"
#include "FWCore/MessageLogger/interface/MessageLogger.h"
#include "FWCore/ParameterSet/interface/ParameterSet.h"
#include "HLTrigger/HLTcore/interface/HLTConfigProvider.h"

#include <set>
#include <string>
#include <vector>

class HLTMuonOfflineAnalyzerTnP : public DQMEDAnalyzer {
public:
  explicit HLTMuonOfflineAnalyzerTnP(const edm::ParameterSet &);

private:
  void dqmBeginRun(const edm::Run &, const edm::EventSetup &) override;
  void bookHistograms(DQMStore::IBooker &, edm::Run const &, edm::EventSetup const &) override;
  void analyze(const edm::Event &, const edm::EventSetup &) override;
  std::vector<std::string> moduleLabels(const std::string &);

  edm::ParameterSet pset_;
  std::string hltProcessName_;
  std::vector<std::string> hltPathsToCheck_;
  HLTMuonMatchAndPlotTnPContainer plotterContainer_;
  HLTConfigProvider hltConfig_;
};

HLTMuonOfflineAnalyzerTnP::HLTMuonOfflineAnalyzerTnP(const edm::ParameterSet &pset)
    : pset_(pset),
      hltProcessName_(pset.getParameter<std::string>("hltProcessName")),
      hltPathsToCheck_(pset.getParameter<std::vector<std::string>>("hltPathsToCheck")),
      plotterContainer_(consumesCollector(), pset) {}

std::vector<std::string> HLTMuonOfflineAnalyzerTnP::moduleLabels(const std::string &path) {
  std::vector<std::string> modules = hltConfig_.moduleLabels(path);
  auto iter = modules.begin();
  while (iter != modules.end()) {
    if ((iter->find("Filtered") == std::string::npos) && (iter->find("hltL1s") == std::string::npos)) {
      iter = modules.erase(iter);
    } else if (iter->find("L1Filtered0") != std::string::npos) {
      iter = modules.erase(iter);
    } else if (iter->find("TracksFiltered") != std::string::npos)
      iter = modules.erase(iter);
    else
      ++iter;
  }
  return modules;
}

void HLTMuonOfflineAnalyzerTnP::dqmBeginRun(const edm::Run &iRun, const edm::EventSetup &iSetup) {
  bool changedConfig;
  if (!hltConfig_.init(iRun, iSetup, hltProcessName_, changedConfig)) {
    edm::LogError("HLTMuonVal") << "Initialization of HLTConfigProvider failed!!";
    return;
  }

  std::set<std::string> hltPaths;
  for (auto const &i : hltPathsToCheck_) {
    for (auto const &j : hltConfig_.triggerNames()) {
      if (j.find(i) != std::string::npos)
        hltPaths.insert(j);
    }
  }

  for (auto const &path : hltPaths) {
    std::vector<std::string> labels = moduleLabels(path);
    for (auto const &label : labels) {
      plotterContainer_.addPlotter(pset_, path, label, label == labels.back());
    }
  }
}

void HLTMuonOfflineAnalyzerTnP::bookHistograms(DQMStore::IBooker &iBooker,
                                               edm::Run const &iRun,
                                               edm::EventSetup const &iSetup) {
  plotterContainer_.beginRun(iBooker, iRun, iSetup);
}

void HLTMuonOfflineAnalyzerTnP::analyze(const edm::Event &iEvent, const edm::EventSetup &iSetup) {
  plotterContainer_.analyze(iEvent, iSetup);
}

DEFINE_FWK_MODULE(HLTMuonOfflineAnalyzerTnP);
