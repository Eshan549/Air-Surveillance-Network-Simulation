#pragma once

#include <algorithm>
#include <cmath>
#include <deque>
#include <iomanip>
#include <memory>
#include <optional>
#include <queue>
#include <random>
#include <sstream>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace asn {

constexpr double kPi = 3.14159265358979323846;

inline std::string fmt1(double value) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(1) << value;
    return oss.str();
}

inline std::string fmt0(double value) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(0) << value;
    return oss.str();
}

enum class GroundTruthType { Drone, FighterJet, CruiseMissile, BallisticMissile };
enum class PredictedType { Unknown, Drone, Jet, Missile };
enum class TrackState { New, Suspected, Classified, Engaged, Destroyed, Escaped, Monitoring };
enum class ThreatLevel { Low, Medium, High, Critical };
enum class InterceptorType { None, SurveillanceDrone, ShortRange, LongRange };

inline std::string to_string(GroundTruthType t) {
    switch (t) {
        case GroundTruthType::Drone: return "Drone";
        case GroundTruthType::FighterJet: return "Fighter Jet";
        case GroundTruthType::CruiseMissile: return "Cruise Missile";
        case GroundTruthType::BallisticMissile: return "Ballistic Missile";
    }
    return "Unknown";
}

inline std::string to_string(PredictedType t) {
    switch (t) {
        case PredictedType::Unknown: return "Unknown";
        case PredictedType::Drone: return "Drone";
        case PredictedType::Jet: return "Jet";
        case PredictedType::Missile: return "Missile";
    }
    return "Unknown";
}

inline std::string to_string(TrackState s) {
    switch (s) {
        case TrackState::New: return "New";
        case TrackState::Suspected: return "Suspected";
        case TrackState::Classified: return "Classified";
        case TrackState::Engaged: return "Engaged";
        case TrackState::Destroyed: return "Destroyed";
        case TrackState::Escaped: return "Escaped";
        case TrackState::Monitoring: return "Monitoring";
    }
    return "Unknown";
}

inline std::string to_string(ThreatLevel t) {
    switch (t) {
        case ThreatLevel::Low: return "Low";
        case ThreatLevel::Medium: return "Medium";
        case ThreatLevel::High: return "High";
        case ThreatLevel::Critical: return "Critical";
    }
    return "Unknown";
}

inline std::string to_string(InterceptorType t) {
    switch (t) {
        case InterceptorType::None: return "None";
        case InterceptorType::SurveillanceDrone: return "Recon";
        case InterceptorType::ShortRange: return "SR-INT";
        case InterceptorType::LongRange: return "LR-INT";
    }
    return "None";
}

struct Observation {
    double speed = 0.0;
    double altitude = 0.0;
    double distance = 0.0;
    double bearingDeg = 0.0;
    double rcs = 0.0;
};

struct Classification {
    PredictedType type = PredictedType::Unknown;
    double confidence = 0.0;
};

struct RouteResult {
    double totalCost = 0.0;
    std::vector<int> path;
};

class EventLogger {
public:
    static EventLogger& instance() {
        static EventLogger logger;
        return logger;
    }

    void clear() { lines_.clear(); }

    void push(double timeSec, const std::string& msg) {
        std::ostringstream oss;
        oss << "[t=" << std::setw(4) << std::setfill('0') << static_cast<int>(std::round(timeSec)) << std::setfill(' ') << "] " << msg;
        lines_.push_front(oss.str());
        while (lines_.size() > 14) lines_.pop_back();
    }

    const std::deque<std::string>& lines() const { return lines_; }

private:
    std::deque<std::string> lines_;
};

class AerialObject {
public:
    AerialObject(int id, double speedKmPerSec, double altitudeKm, double distanceKm, double bearingDeg, bool hostile, double rcs)
        : id_(id), speedKmPerSec_(speedKmPerSec), altitudeKm_(altitudeKm), distanceKm_(distanceKm), bearingDeg_(bearingDeg),
          hostile_(hostile), rcs_(rcs) {}

    virtual ~AerialObject() = default;

    virtual void update(double dt) = 0;
    virtual GroundTruthType type() const = 0;

    int id() const { return id_; }
    double speed() const { return speedKmPerSec_; }
    double altitude() const { return altitudeKm_; }
    double distance() const { return distanceKm_; }
    double bearingDeg() const { return bearingDeg_; }
    bool hostile() const { return hostile_; }
    bool active() const { return active_; }
    bool destroyed() const { return destroyed_; }
    bool escaped() const { return escaped_; }
    double rcs() const { return rcs_; }

    void markDestroyed() {
        destroyed_ = true;
        active_ = false;
    }

    void markEscaped() {
        escaped_ = true;
        active_ = false;
    }

protected:
    void advanceTowardCore(double dt) {
        distanceKm_ = std::max(0.0, distanceKm_ - speedKmPerSec_ * dt);
        if (distanceKm_ <= 0.1 && active_) {
            markEscaped();
        }
    }

    int id_;
    double speedKmPerSec_;
    double altitudeKm_;
    double distanceKm_;
    double bearingDeg_;
    bool hostile_;
    bool active_ = true;
    bool destroyed_ = false;
    bool escaped_ = false;
    double rcs_;
};

class Drone final : public AerialObject {
public:
    Drone(int id, double speedKmPerSec, double altitudeKm, double distanceKm, double bearingDeg, bool hostile, double rcs)
        : AerialObject(id, speedKmPerSec, altitudeKm, distanceKm, bearingDeg, hostile, rcs) {}

    void update(double dt) override { advanceTowardCore(dt); }
    GroundTruthType type() const override { return GroundTruthType::Drone; }
};

class FighterJet final : public AerialObject {
public:
    FighterJet(int id, double speedKmPerSec, double altitudeKm, double distanceKm, double bearingDeg, bool hostile, double rcs)
        : AerialObject(id, speedKmPerSec, altitudeKm, distanceKm, bearingDeg, hostile, rcs) {}

    void update(double dt) override { advanceTowardCore(dt); }
    GroundTruthType type() const override { return GroundTruthType::FighterJet; }
};

class CruiseMissile final : public AerialObject {
public:
    CruiseMissile(int id, double speedKmPerSec, double altitudeKm, double distanceKm, double bearingDeg, bool hostile, double rcs)
        : AerialObject(id, speedKmPerSec, altitudeKm, distanceKm, bearingDeg, hostile, rcs) {}

    void update(double dt) override { advanceTowardCore(dt); }
    GroundTruthType type() const override { return GroundTruthType::CruiseMissile; }
};

class BallisticMissile final : public AerialObject {
public:
    BallisticMissile(int id, double speedKmPerSec, double altitudeKm, double distanceKm, double bearingDeg, bool hostile, double rcs)
        : AerialObject(id, speedKmPerSec, altitudeKm, distanceKm, bearingDeg, hostile, rcs) {}

    void update(double dt) override { advanceTowardCore(dt); }
    GroundTruthType type() const override { return GroundTruthType::BallisticMissile; }
};

class RadarSystem {
public:
    explicit RadarSystem(double rangeKm = 160.0) : rangeKm_(rangeKm) {}

    std::optional<Observation> scan(const AerialObject& obj) const {
        if (!obj.active() || obj.distance() > rangeKm_) return std::nullopt;

        Observation obs;
        obs.speed = obj.speed();
        obs.altitude = obj.altitude();
        obs.distance = obj.distance();
        obs.bearingDeg = obj.bearingDeg();
        obs.rcs = obj.rcs();
        return obs;
    }

    double rangeKm() const { return rangeKm_; }

private:
    double rangeKm_;
};

class Classifier {
public:
    Classification classify(const Observation& obs, int scanCount) const {
        Classification c;

        if (obs.speed < 0.35 && obs.altitude < 2.5) {
            c.type = PredictedType::Drone;
        } else if (obs.speed < 1.2 && obs.altitude < 15.0) {
            c.type = PredictedType::Jet;
        } else {
            c.type = PredictedType::Missile;
        }

        c.confidence = (scanCount >= 2) ? 0.90 : 0.65;
        return c;
    }
};

class ThreatAnalyzer {
public:
    ThreatLevel analyze(const Observation& obs, PredictedType predicted) const {
        double eta = obs.speed > 0.001 ? obs.distance / obs.speed : 999.0;
        if (predicted == PredictedType::Missile && eta < 50.0) return ThreatLevel::Critical;
        if (predicted == PredictedType::Missile || eta < 80.0) return ThreatLevel::High;
        if (predicted == PredictedType::Jet || eta < 140.0) return ThreatLevel::Medium;
        return ThreatLevel::Low;
    }
};

class Graph {
public:
    explicit Graph(int n = 0) : adj_(static_cast<size_t>(n)) {}

    void reset(int n) { adj_.assign(static_cast<size_t>(n), {}); }

    void addEdge(int u, int v, double w, bool bidirectional = true) {
        if (u >= static_cast<int>(adj_.size()) || v >= static_cast<int>(adj_.size())) return;
        adj_[u].push_back({v, w});
        if (bidirectional) adj_[v].push_back({u, w});
    }

    RouteResult shortestPath(int source, int target) const {
        const double inf = 1e18;
        std::vector<double> dist(adj_.size(), inf);
        std::vector<int> parent(adj_.size(), -1);
        using Item = std::pair<double, int>;
        std::priority_queue<Item, std::vector<Item>, std::greater<Item>> pq;
        dist[static_cast<size_t>(source)] = 0.0;
        pq.push({0.0, source});

        while (!pq.empty()) {
            Item top = pq.top();
            pq.pop();
            double d = top.first;
            int u = top.second;
            if (d > dist[static_cast<size_t>(u)] + 1e-9) continue;
            if (u == target) break;
            for (const auto& edge : adj_[static_cast<size_t>(u)]) {
                int v = edge.first;
                double w = edge.second;
                if (dist[static_cast<size_t>(v)] > d + w) {
                    dist[static_cast<size_t>(v)] = d + w;
                    parent[static_cast<size_t>(v)] = u;
                    pq.push({dist[static_cast<size_t>(v)], v});
                }
            }
        }

        RouteResult result;
        result.totalCost = dist[static_cast<size_t>(target)];
        if (result.totalCost >= inf / 2) return result;
        for (int cur = target; cur != -1; cur = parent[static_cast<size_t>(cur)]) {
            result.path.push_back(cur);
        }
        std::reverse(result.path.begin(), result.path.end());
        return result;
    }

private:
    std::vector<std::vector<std::pair<int, double>>> adj_;
};

struct TrackInfo {
    int id = 0;
    bool hostile = false;
    Observation lastObservation{};
    Classification classification{};
    ThreatLevel threat = ThreatLevel::Low;
    TrackState state = TrackState::New;
    int scanCount = 0;
    bool engaged = false;
    std::string assignedBase = "-";
    std::string interceptor = "-";
    double commLatencyMs = 0.0;
    double responseTimeSec = 0.0;
    double interceptEtaSec = 0.0;
    bool visible = false;
};

struct Blip {
    int id = 0;
    double x = 0.0;
    double y = 0.0;
    TrackState state = TrackState::New;
    PredictedType predicted = PredictedType::Unknown;
};

struct DashboardRow {
    std::string id;
    std::string predictedType;
    std::string confidence;
    std::string distance;
    std::string altitude;
    std::string eta;
    std::string threat;
    std::string status;
    std::string route;
};

struct Snapshot {
    double timeSec = 0.0;
    int totalSpawned = 0;
    int activeTracks = 0;
    int engagedTracks = 0;
    int destroyed = 0;
    int escaped = 0;
    int monitored = 0;
    std::vector<DashboardRow> rows;
    std::vector<Blip> blips;
    std::deque<std::string> logs;
};

struct Engagement {
    InterceptorType interceptor = InterceptorType::None;
    std::string baseName = "-";
    double responseTimeSec = 0.0;
    double launchTimeSec = 0.0;
    double interceptTimeSec = 0.0;
    double totalTimeSec = 0.0;
    bool resolved = false;
};

class DefenseNetwork {
public:
    DefenseNetwork() { build(); }

    RouteResult routeToC2(int radarNode) const {
        return communication_.shortestPath(radarNode, nodeC2_);
    }

    std::pair<std::string, double> chooseBestBase(int zoneNode) const {
        std::vector<std::pair<std::string, double>> options;
        options.push_back({"Base North", response_.shortestPath(nodeBaseNorth_, zoneNode).totalCost});
        options.push_back({"Base South", response_.shortestPath(nodeBaseSouth_, zoneNode).totalCost});
        options.push_back({"Base East", response_.shortestPath(nodeBaseEast_, zoneNode).totalCost});
        return *std::min_element(options.begin(), options.end(), [](const auto& a, const auto& b) {
            return a.second < b.second;
        });
    }

    int zoneForBearing(double bearingDeg) const {
        if (bearingDeg < 90.0) return nodeZoneNE_;
        if (bearingDeg < 180.0) return nodeZoneNW_;
        if (bearingDeg < 270.0) return nodeZoneSW_;
        return nodeZoneSE_;
    }

private:
    void build() {
        communication_.reset(6);
        response_.reset(7);

        communication_.addEdge(0, 2, 11.0);
        communication_.addEdge(0, 5, 15.0);
        communication_.addEdge(1, 3, 8.0);
        communication_.addEdge(1, 5, 13.0);
        communication_.addEdge(2, 4, 6.0);
        communication_.addEdge(3, 4, 7.0);
        communication_.addEdge(5, 4, 9.0);
        communication_.addEdge(2, 3, 5.0);

        response_.addEdge(0, 3, 7.0);
        response_.addEdge(0, 4, 6.0);
        response_.addEdge(0, 6, 10.0);
        response_.addEdge(1, 5, 5.0);
        response_.addEdge(1, 6, 6.5);
        response_.addEdge(1, 4, 11.0);
        response_.addEdge(2, 3, 5.5);
        response_.addEdge(2, 6, 4.5);
        response_.addEdge(2, 5, 8.0);
        response_.addEdge(3, 4, 6.0);
        response_.addEdge(5, 6, 6.0);
    }

    Graph communication_;
    Graph response_;
    const int nodeC2_ = 4;
    const int nodeBaseNorth_ = 0;
    const int nodeBaseSouth_ = 1;
    const int nodeBaseEast_ = 2;
    const int nodeZoneNE_ = 3;
    const int nodeZoneNW_ = 4;
    const int nodeZoneSW_ = 5;
    const int nodeZoneSE_ = 6;
};

class DefenseSystem {
public:
    Engagement decide(const TrackInfo& track, const DefenseNetwork& network) const {
        Engagement engagement;
        engagement.interceptor = chooseInterceptor(track);
        if (engagement.interceptor == InterceptorType::None) return engagement;

        int zoneNode = network.zoneForBearing(track.lastObservation.bearingDeg);
        std::pair<std::string, double> best = network.chooseBestBase(zoneNode);
        engagement.baseName = best.first;
        engagement.responseTimeSec = best.second;
        return engagement;
    }

private:
    static InterceptorType chooseInterceptor(const TrackInfo& track) {
        if (track.classification.type == PredictedType::Drone && track.threat == ThreatLevel::Low) {
            return InterceptorType::SurveillanceDrone;
        }
        if (track.classification.type == PredictedType::Missile || track.threat == ThreatLevel::Critical) {
            return InterceptorType::LongRange;
        }
        if (track.classification.type == PredictedType::Jet || track.threat == ThreatLevel::High || track.threat == ThreatLevel::Medium) {
            return InterceptorType::ShortRange;
        }
        return InterceptorType::None;
    }
};

class SimulationEngine {
public:
    explicit SimulationEngine(unsigned seed = 42)
        : rng_(seed), seed_(seed), radar_(160.0) {
        reset();
    }

    void reset() {
        rng_.seed(seed_);
        objects_.clear();
        tracks_.clear();
        totalSpawned_ = 0;
        destroyed_ = 0;
        escaped_ = 0;
        monitored_ = 0;
        engagements_.clear();
        timeSec_ = 0.0;
        nextId_ = 1;
        EventLogger::instance().clear();
        EventLogger::instance().push(timeSec_, "System initialized. Surveillance network online.");
    }

    void step(double dt) {
        timeSec_ += dt;
        maybeSpawn();
        updateObjects(dt);
        radarScan();
        processTracks();
        resolveEngagements();
        cleanup();
    }

    Snapshot snapshot() const {
        Snapshot s;
        s.timeSec = timeSec_;
        s.totalSpawned = totalSpawned_;
        s.destroyed = destroyed_;
        s.escaped = escaped_;
        s.monitored = monitored_;
        s.logs = EventLogger::instance().lines();

        for (const auto& item : tracks_) {
            const TrackInfo& track = item.second;
            if (!track.visible && track.state != TrackState::Destroyed && track.state != TrackState::Escaped) continue;
            DashboardRow row;
            row.id = "T-" + std::to_string(track.id);
            row.predictedType = to_string(track.classification.type);
            row.confidence = fmt0(track.classification.confidence * 100.0) + "%";
            row.distance = fmt1(track.lastObservation.distance) + " km";
            row.altitude = fmt1(track.lastObservation.altitude) + " km";
            double eta = track.lastObservation.speed > 0.001 ? track.lastObservation.distance / track.lastObservation.speed : 999.0;
            row.eta = fmt0(eta) + " s";
            row.threat = to_string(track.threat);
            row.status = to_string(track.state);
            row.route = track.assignedBase + (track.interceptor != "-" ? " / " + track.interceptor : "");
            if (track.engaged && track.interceptEtaSec > 0.0) {
                row.route += " / ETA " + fmt0(track.interceptEtaSec) + "s";
            }
            s.rows.push_back(row);

            if (track.state != TrackState::Destroyed && track.state != TrackState::Escaped) {
                ++s.activeTracks;
                if (track.engaged) ++s.engagedTracks;
                double radiusNorm = std::max(0.0, std::min(track.lastObservation.distance / radar_.rangeKm(), 1.0));
                double angle = (90.0 - track.lastObservation.bearingDeg) * kPi / 180.0;
                Blip blip;
                blip.id = track.id;
                blip.x = std::cos(angle) * radiusNorm;
                blip.y = -std::sin(angle) * radiusNorm;
                blip.state = track.state;
                blip.predicted = track.classification.type;
                s.blips.push_back(blip);
            }
        }

        std::sort(s.rows.begin(), s.rows.end(), [](const DashboardRow& a, const DashboardRow& b) {
            return a.id < b.id;
        });
        return s;
    }

private:
    double random01() {
        return static_cast<double>(rng_()) / static_cast<double>(rng_.max());
    }

    double randomRange(double low, double high) {
        return low + (high - low) * random01();
    }

    bool chance(double probability) {
        return random01() < probability;
    }

    void maybeSpawn() {
        if (objects_.size() >= 8) return;
        if (!chance(0.10)) return;

        int id = nextId_++;
        double bearing = randomRange(0.0, 360.0);
        std::unique_ptr<AerialObject> obj;

        int profile = static_cast<int>(randomRange(0.0, 4.0));
        if (profile == 0) {
            bool hostile = chance(0.55);
            obj = std::make_unique<Drone>(id, randomRange(0.15, 0.25), randomRange(0.5, 1.8), randomRange(120.0, 200.0), bearing, hostile, 0.4);
        } else if (profile == 1) {
            bool hostile = chance(0.70);
            obj = std::make_unique<FighterJet>(id, randomRange(0.70, 1.00), randomRange(5.0, 12.0), randomRange(130.0, 230.0), bearing, hostile, 1.5);
        } else if (profile == 2) {
            obj = std::make_unique<CruiseMissile>(id, randomRange(0.85, 1.10), randomRange(0.5, 2.5), randomRange(140.0, 250.0), bearing, true, 0.8);
        } else {
            obj = std::make_unique<BallisticMissile>(id, randomRange(1.7, 2.5), randomRange(18.0, 30.0), randomRange(170.0, 300.0), bearing, true, 1.0);
        }

        EventLogger::instance().push(timeSec_, "New aerial contact seeded beyond radar perimeter.");
        objects_.push_back(std::move(obj));
        ++totalSpawned_;
    }

    void updateObjects(double dt) {
        for (auto& obj : objects_) {
            if (obj->active()) obj->update(dt);
        }
    }

    void radarScan() {
        for (auto& obj : objects_) {
            if (!obj->active()) continue;
            std::optional<Observation> obs = radar_.scan(*obj);
            if (!obs) continue;

            int id = obj->id();
            TrackInfo& track = tracks_[id];
            bool wasVisible = track.visible;
            track.id = id;
            track.visible = true;
            track.lastObservation = *obs;
            track.scanCount += 1;
            track.hostile = obj->hostile();
            track.classification = classifier_.classify(*obs, track.scanCount);
            track.threat = threatAnalyzer_.analyze(*obs, track.classification.type);

            int radarNode = obs->bearingDeg < 180.0 ? 0 : 1;
            RouteResult comm = network_.routeToC2(radarNode);
            track.commLatencyMs = comm.totalCost;

            if (!wasVisible) {
                EventLogger::instance().push(timeSec_, "Track T-" + std::to_string(id) + " detected by radar.");
                track.state = TrackState::New;
            } else if (track.classification.confidence < 0.80) {
                track.state = TrackState::Suspected;
            } else if (!track.engaged) {
                track.state = obj->hostile() ? TrackState::Classified : TrackState::Monitoring;
            }
        }
    }

    void processTracks() {
        for (auto& obj : objects_) {
            int id = obj->id();
            auto it = tracks_.find(id);
            if (it == tracks_.end()) continue;
            TrackInfo& track = it->second;
            if (!track.visible || track.engaged || !obj->active()) continue;

            bool shouldRespond = obj->hostile() && (
                track.threat == ThreatLevel::Critical ||
                track.threat == ThreatLevel::High ||
                track.classification.type == PredictedType::Missile ||
                (track.classification.type == PredictedType::Jet && track.classification.confidence >= 0.80)
            );

            if (!shouldRespond) {
                track.state = TrackState::Monitoring;
                continue;
            }

            Engagement engagement = defense_.decide(track, network_);
            if (engagement.interceptor == InterceptorType::None) {
                track.state = TrackState::Monitoring;
                continue;
            }

            engagement.launchTimeSec = timeSec_;
            engagement.totalTimeSec = computeInterceptTime(*obj, engagement);
            engagement.interceptTimeSec = timeSec_ + engagement.totalTimeSec;

            track.engaged = true;
            track.assignedBase = engagement.baseName;
            track.interceptor = to_string(engagement.interceptor);
            track.responseTimeSec = engagement.responseTimeSec;
            track.interceptEtaSec = engagement.totalTimeSec;
            track.state = TrackState::Engaged;
            engagements_[id] = engagement;

            EventLogger::instance().push(
                timeSec_,
                "Interceptor launched on T-" + std::to_string(id) +
                " from " + engagement.baseName +
                " (impact in ~" + fmt0(engagement.totalTimeSec) + "s)."
            );
        }
    }

    double interceptorCruiseSpeed(InterceptorType type) const {
        switch (type) {
            case InterceptorType::SurveillanceDrone: return 0.80;
            case InterceptorType::ShortRange: return 3.00;
            case InterceptorType::LongRange: return 4.50;
            case InterceptorType::None: return 0.0;
        }
        return 0.0;
    }

    double computeInterceptTime(const AerialObject& obj, const Engagement& engagement) const {
        double interceptorSpeed = interceptorCruiseSpeed(engagement.interceptor);
        double closureSpeed = interceptorSpeed - obj.speed() * 0.20;
        if (closureSpeed < 0.25) {
            closureSpeed = interceptorSpeed * 0.85;
        }

        double pursuitTime = obj.distance() / closureSpeed;
        double altitudeFactor = 1.0 + obj.altitude() / 120.0;
        double maneuverFactor = 1.0;
        if (obj.type() == GroundTruthType::Drone) maneuverFactor = 1.05;
        else if (obj.type() == GroundTruthType::FighterJet) maneuverFactor = 1.10;
        else if (obj.type() == GroundTruthType::CruiseMissile) maneuverFactor = 1.04;
        else if (obj.type() == GroundTruthType::BallisticMissile) maneuverFactor = 1.12;

        double total = engagement.responseTimeSec * 0.85 + pursuitTime * altitudeFactor * maneuverFactor * 0.80;
        return std::max(1.5, total);
    }

    void resolveEngagements() {
        for (auto& obj : objects_) {
            int id = obj->id();
            auto engIt = engagements_.find(id);
            if (engIt == engagements_.end()) continue;
            if (!obj->active()) continue;

            auto trackIt = tracks_.find(id);
            if (trackIt == tracks_.end()) continue;
            TrackInfo& track = trackIt->second;
            Engagement& engagement = engIt->second;

            track.interceptEtaSec = std::max(0.0, engagement.interceptTimeSec - timeSec_);
            if (timeSec_ + 1e-9 < engagement.interceptTimeSec) {
                continue;
            }

            obj->markDestroyed();
            engagement.resolved = true;
            track.state = TrackState::Destroyed;
            track.interceptEtaSec = 0.0;
            ++destroyed_;
            EventLogger::instance().push(timeSec_, "T-" + std::to_string(id) + " destroyed by " + track.interceptor + ".");
        }
    }

    void cleanup() {
        for (auto& obj : objects_) {
            int id = obj->id();
            auto trackIt = tracks_.find(id);
            if (obj->escaped()) {
                ++escaped_;
                if (trackIt != tracks_.end()) {
                    trackIt->second.state = TrackState::Escaped;
                    trackIt->second.interceptEtaSec = 0.0;
                    EventLogger::instance().push(timeSec_, "Track T-" + std::to_string(id) + " breached the defense ring before interception.");
                }
                engagements_.erase(id);
            } else if (obj->destroyed()) {
                engagements_.erase(id);
            }
        }

        objects_.erase(std::remove_if(objects_.begin(), objects_.end(), [](const auto& obj) {
            return !obj->active();
        }), objects_.end());
    }

    std::mt19937 rng_;
    unsigned seed_;
    RadarSystem radar_;
    Classifier classifier_;
    ThreatAnalyzer threatAnalyzer_;
    DefenseNetwork network_;
    DefenseSystem defense_;
    std::vector<std::unique_ptr<AerialObject>> objects_;
    std::unordered_map<int, TrackInfo> tracks_;
    std::unordered_map<int, Engagement> engagements_;
    int totalSpawned_ = 0;
    int destroyed_ = 0;
    int escaped_ = 0;
    int monitored_ = 0;
    double timeSec_ = 0.0;
    int nextId_ = 1;
};

} // namespace asn
