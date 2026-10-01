// #include "actor/AbstractActorShell.h"
// #include "actor/BaseActor.h"
// #include "actor/GameWorld.h"
//
//
// namespace uranus::actor {
//     AbstractActorShell::AbstractActorShell(DefaultEventLoop<Envelope> *loop, const ExecutorID &id)
//         : DefaultExecutor(loop, id) {
//     }
//
//     AbstractActorShell::~AbstractActorShell() {
//     }
//
//     BaseActor *AbstractActorShell::GetActor() const {
//         return handle_.get();
//     }
//
//     void AbstractActorShell::InitialActor(ActorHandle &&actor, const DataAsset *data) {
//         handle_ = std::move(actor);
//         handle_->OnInitial(data);
//     }
//
//     void AbstractActorShell::SendPackage(const int flag, const int64_t target, PackageUnique &&pkg) {
//         pipeline_->SendPackage(flag, target, std::move(pkg));
//     }
//
//     void AbstractActorShell::Start() {
//         DefaultExecutor::Start();
//         handle_->OnStart();
//     }
//
//     void AbstractActorShell::Dispose() {
//         DefaultExecutor::Dispose();
//         handle_->OnTerminate();
//     }
//
//     void AbstractActorShell::ProcessExecutable(Envelope &&evl) {
//         pipeline_->FireEnvelope(std::move(evl));
//     }
//
//     GameWorld *AbstractActorShell::GetWorld() const {
//         return dynamic_cast<GameWorld *>(this->GetEventLoop());
//     }
//
//     ServerModule *AbstractActorShell::GetModule(const string &name) const {
//         return GetWorld()->GetModule(name);
//     }
//
//     ActorShellPipeline *AbstractActorShell::GetPipeline() const {
//         return pipeline_.get();
//     }
// }
