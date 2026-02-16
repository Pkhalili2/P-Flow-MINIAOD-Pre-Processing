// File: MyAnalysis/AK8FlatTreeProducer/plugins/AK15FlatTreeProducer.cc

#include "FWCore/Framework/interface/Frameworkfwd.h"
#include "FWCore/Framework/interface/one/EDAnalyzer.h"
#include "FWCore/Framework/interface/Event.h"
#include "FWCore/Framework/interface/MakerMacros.h"
#include "FWCore/ParameterSet/interface/ParameterSet.h"

#include "DataFormats/PatCandidates/interface/Jet.h"
#include "DataFormats/PatCandidates/interface/Muon.h"
#include "DataFormats/PatCandidates/interface/Electron.h"
#include "DataFormats/JetReco/interface/GenJet.h"
#include "DataFormats/PatCandidates/interface/PackedCandidate.h"
#include "FWCore/Framework/interface/EventSetup.h"
#include "FWCore/Utilities/interface/InputTag.h"

#include "DataFormats/Math/interface/deltaPhi.h"

#include "CommonTools/UtilAlgos/interface/TFileService.h"
#include "FWCore/ServiceRegistry/interface/Service.h"

#include "TTree.h"
#include "TLorentzVector.h"

#include <cmath>
#include <vector>
#include <iostream>
#include <cstdint>

typedef std::vector<pat::Jet> JetCollection;

class AK15FlatTreeProducer : public edm::one::EDAnalyzer<edm::one::SharedResources> {
public:
  explicit AK15FlatTreeProducer(const edm::ParameterSet&);
  ~AK15FlatTreeProducer() override;

private:
  void beginJob() override;
  void analyze(const edm::Event&, const edm::EventSetup&) override;
  void endJob() override;

  void registerBranches(TTree* tree);

  // Deterministic split helper (run,lumi,event) -> bucket 0..9
  int splitBucket(const edm::EventID& id) const;

  edm::EDGetTokenT<JetCollection> recoJetsToken_;
  edm::EDGetTokenT<std::vector<pat::Muon>> muonsToken_;
  edm::EDGetTokenT<std::vector<pat::Electron>> electronsToken_;

  // Output trees (written via TFileService)
  TTree* tree_all_{nullptr};
  TTree* tree_train_{nullptr};
  TTree* tree_val_{nullptr};
  TTree* tree_test_{nullptr};

  // Config
  bool is_signal_new_{false};
  bool doSplit_{false}; // default false: write only one tree

  std::vector<double> Part_E_, Part_PX_, Part_PY_, Part_PZ_;
  std::vector<double> Part_E_log_, Part_P_, Part_P_log_, Part_Etarel_, Part_Phirel_;

  double truthPX_, truthPY_, truthPZ_, truthE_;
  double E_tot_, PX_tot_, PY_tot_, PZ_tot_, P_tot_, Eta_tot_, Phi_tot_;
  int nPart_, idx_, origIdx_, ttv_;
};

AK15FlatTreeProducer::AK15FlatTreeProducer(const edm::ParameterSet& iConfig) {
  usesResource("TFileService");


  recoJetsToken_ = consumes<JetCollection>(edm::InputTag("selectedPatJetsAK15PFCHS", "", "NANO"));

  muonsToken_ = consumes<std::vector<pat::Muon>>(iConfig.getParameter<edm::InputTag>("muons"));
  electronsToken_ = consumes<std::vector<pat::Electron>>(iConfig.getParameter<edm::InputTag>("electrons"));

  is_signal_new_ = iConfig.getParameter<bool>("isSignal");

  doSplit_ = iConfig.existsAs<bool>("doSplit") ? iConfig.getParameter<bool>("doSplit") : false;
}

AK15FlatTreeProducer::~AK15FlatTreeProducer() {}

void AK15FlatTreeProducer::registerBranches(TTree* tree) {
  tree->Branch("nPart", &nPart_);
  tree->Branch("Part_E", &Part_E_);
  tree->Branch("Part_PX", &Part_PX_);
  tree->Branch("Part_PY", &Part_PY_);
  tree->Branch("Part_PZ", &Part_PZ_);
  tree->Branch("Part_E_log", &Part_E_log_);
  tree->Branch("Part_P", &Part_P_);
  tree->Branch("Part_P_log", &Part_P_log_);
  tree->Branch("Part_Etarel", &Part_Etarel_);
  tree->Branch("Part_Phirel", &Part_Phirel_);
  tree->Branch("truthPX", &truthPX_);
  tree->Branch("truthPY", &truthPY_);
  tree->Branch("truthPZ", &truthPZ_);
  tree->Branch("truthE", &truthE_);
  tree->Branch("E_tot", &E_tot_);
  tree->Branch("PX_tot", &PX_tot_);
  tree->Branch("PY_tot", &PY_tot_);
  tree->Branch("PZ_tot", &PZ_tot_);
  tree->Branch("P_tot", &P_tot_);
  tree->Branch("Eta_tot", &Eta_tot_);
  tree->Branch("Phi_tot", &Phi_tot_);
  tree->Branch("is_signal_new", &is_signal_new_);
  tree->Branch("idx", &idx_);
  tree->Branch("origIdx", &origIdx_);
  tree->Branch("ttv", &ttv_);
}


int AK15FlatTreeProducer::splitBucket(const edm::EventID& id) const {
  uint64_t x = 1469598103934665603ULL;
  auto mix = [&](uint64_t v) {
    x ^= v;
    x *= 1099511628211ULL;
  };
  mix(static_cast<uint64_t>(id.run()));
  mix(static_cast<uint64_t>(id.luminosityBlock()));
  mix(static_cast<uint64_t>(id.event()));
  return static_cast<int>(x % 10ULL); // 0..9
}

void AK15FlatTreeProducer::beginJob() {
  edm::Service<TFileService> fs;

  if (!fs.isAvailable()) {
    throw cms::Exception("AK15FlatTreeProducer") << "TFileService is not available. "
                                                << "Enable it in the cfg via process.TFileService.";
  }

  if (!doSplit_) {
    tree_all_ = fs->make<TTree>("Events", "All events");
    registerBranches(tree_all_);
  } else {
    tree_train_ = fs->make<TTree>("Events_train", "Training events");
    registerBranches(tree_train_);

    tree_val_ = fs->make<TTree>("Events_val", "Validation events");
    registerBranches(tree_val_);

    tree_test_ = fs->make<TTree>("Events_test", "Test events");
    registerBranches(tree_test_);
  }
}

void AK15FlatTreeProducer::analyze(const edm::Event& iEvent, const edm::EventSetup&) {
  Part_E_.clear(); Part_PX_.clear(); Part_PY_.clear(); Part_PZ_.clear();
  Part_E_log_.clear(); Part_P_.clear(); Part_P_log_.clear();
  Part_Etarel_.clear(); Part_Phirel_.clear();

  nPart_ = 0;
  E_tot_ = PX_tot_ = PY_tot_ = PZ_tot_ = P_tot_ = Eta_tot_ = Phi_tot_ = -999.;
  truthPX_ = truthPY_ = truthPZ_ = truthE_ = -999.;

  idx_ = static_cast<int>(iEvent.id().event());
  origIdx_ = static_cast<int>(iEvent.id().event());
  ttv_ = 0;

  edm::Handle<JetCollection> recoJets;
  edm::Handle<std::vector<pat::Muon>> muons;
  edm::Handle<std::vector<pat::Electron>> electrons;

  iEvent.getByToken(recoJetsToken_, recoJets);
  iEvent.getByToken(muonsToken_, muons);
  iEvent.getByToken(electronsToken_, electrons);

  if (!recoJets.isValid() || !muons.isValid() || !electrons.isValid()) {
    return;
  }

  const pat::Jet* selectedJet = nullptr;
  float max_pt = -1.0;

  for (const auto& jet : *recoJets) {
    if (jet.pt() < 170.0 || std::abs(jet.eta()) > 3.0) continue;

    bool has_valid_lepton = false;

    for (const auto& mu : *muons) {
      if (mu.pt() > 30.0 && std::abs(mu.eta()) < 2.5) {
        const double relIso = mu.pfIsolationR04().sumChargedHadronPt / mu.pt();
        if (relIso < 0.3) {
          if (reco::deltaPhi(jet.phi(), mu.phi()) > 1.5) {
            has_valid_lepton = true;
            break;
          }
        }
      }
    }

    if (!has_valid_lepton) {
      for (const auto& ele : *electrons) {
        if (ele.pt() > 30.0 && std::abs(ele.eta()) < 2.5) {
          const double relIso = ele.pfIsolationVariables().sumChargedHadronPt / ele.pt();
          if (relIso < 0.3) {
            if (reco::deltaPhi(jet.phi(), ele.phi()) > 1.5) {
              has_valid_lepton = true;
              break;
            }
          }
        }
      }
    }

    if (!has_valid_lepton) continue;

    if (jet.pt() > max_pt) {
      max_pt = jet.pt();
      selectedJet = &jet;
    }
  }

  if (!selectedJet) return;

  E_tot_ = selectedJet->energy();
  PX_tot_ = selectedJet->px();
  PY_tot_ = selectedJet->py();
  PZ_tot_ = selectedJet->pz();
  P_tot_ = selectedJet->p();
  Eta_tot_ = selectedJet->eta();
  Phi_tot_ = selectedJet->phi();

  const reco::GenJet* genJet = selectedJet->genJet();
  if (genJet) {
    TLorentzVector genVec;
    genVec.SetPtEtaPhiE(genJet->pt(), genJet->eta(), genJet->phi(), genJet->energy());
    truthPX_ = genVec.Px();
    truthPY_ = genVec.Py();
    truthPZ_ = genVec.Pz();
    truthE_  = genVec.E();
  }

  for (const auto& cand : selectedJet->daughterPtrVector()) {
    const pat::PackedCandidate* pf = dynamic_cast<const pat::PackedCandidate*>(cand.get());
    if (!pf) continue;

    const double p = pf->p();
    const double e = pf->energy();
    const double dEta = pf->eta() - selectedJet->eta();
    const double dPhi = reco::deltaPhi(pf->phi(), selectedJet->phi());

    Part_E_.push_back(e);
    Part_PX_.push_back(pf->px());
    Part_PY_.push_back(pf->py());
    Part_PZ_.push_back(pf->pz());
    Part_E_log_.push_back(std::log(e + 1e-6));
    Part_P_.push_back(p);
    Part_P_log_.push_back(std::log(p + 1e-6));
    Part_Etarel_.push_back(dEta);
    Part_Phirel_.push_back(dPhi);
  }

  nPart_ = static_cast<int>(Part_E_.size());
  if (nPart_ <= 0) return;

  if (!doSplit_) {
    tree_all_->Fill();
  } else {
    const int b = splitBucket(iEvent.id());
    // Match the old 80/10/10 convention:
    // test: bucket 0 (10%)
    // val:  bucket 9 (10%)
    // train: buckets 1-8 (80%)
    if (b == 0) tree_test_->Fill();
    else if (b == 9) tree_val_->Fill();
    else tree_train_->Fill();
  }
}

void AK15FlatTreeProducer::endJob() {
}

DEFINE_FWK_MODULE(AK15FlatTreeProducer);
