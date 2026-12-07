# Asset-free actual SDK rasterization lab

This Windows Actions integration test compiles the actual SDK D3D12 renderer,
shader translator, vertex/texture code, threaded queue and kernel allocator from
`99078b119b5d5e0d1d6afb1390e29437c0c984c0`, with ImGui v1.91.0 at
`8199457a7d9e453f8d3d9cadc14683fb54a858b5`. It requires Visual Studio clang-cl
because the pinned SDK uses GNU attributes and builtins. Compilation is bounded
to two workers and the job to 20 minutes.

The sole SDK deviation is adapter selection in a disposable translation-unit
copy: require `EnumWarpAdapter`, verify the software-adapter flag and prohibit
fallback. Preparation checks the exact SDK commit, original source SHA256 and
replacement anchor before writing. Original SDK files and production code are
unchanged. This is real D3D12 software rasterization through the full backend,
not a hardware performance test, toy rasterizer or shader-only compilation.

The harness supplies a hidden HWND, an ImGui context and minimal host interfaces.
It initializes actual guest memory, creates its own color/depth surfaces using
the pinned texture-header decoder, then exercises `PrepareModPlaceholderDraw`
and `SubmitModPlaceholder` with the actual `ModPlaceholderUploadKernel` and
`CreateThreadedBackend(CreateBackend())`. The real queue fence must complete
before upload storage is freed. Instrumentation checks resource busy state,
29 released header/data pairs in the current marker suite and unchanged allocation totals/input State. The six additional leases cover both projections with an eligible third marker wholly outside the depth volume.

The full-ticket presentation decoder and batch submitter also receive a
synthetic four-human facade frame and render three separated peer markers.
Three center colors and untouched exterior are checked; rejected scope must
allocate nothing. This tests the real rendering path, not the live JNI or
BLACK camera.

Two further sequential owned-surface views decode independent host/guest local
scene identities and a matching two-person synthetic ticket. Distinct diagonal
horizontal projection scales place the opposite peer at different readback
positions. Both views require the opposite peer's color and clear pixels at
their local self position and an identity-only position. This extends real SDK
pixel evidence, not concurrent rendering, camera attestation or Android play.

The mod-owned human silhouette tapers its forward face and rotates about its
feet using the already bounded canonical yaw field. Two additional top-down
synthetic views hold position constant and reverse heading from +90 to -90 degrees;
color readback must swap the broad-rear and narrow-front test pixels. This
uses the same 36-vertex fenced upload per human, not an original actor, actual
weapon aim, collision or a new network message.

Eight further synthetic role views exercise the production marker tint for
held RT, held A, both and release. The opposite peer's base color is blended
with a fixed tint; the normal color returns on release. The same geometry,
self-exclusion, untouched exterior and fence accounting are required. These
colors indicate controller intent only, not a shot, hit, jump, or animation.

Two more owned-surface views overlap two different peer silhouettes at disjoint
projected depth intervals. Reversing synthetic projection depth reverses which
peer is nearer. The center pixel must match the nearer peer in both views,
without enabling world depth writes. Intersecting or clipped depth intervals
are not a general per-pixel occlusion solution.

`Backend::Sync` reads back owned color pixels. Assertions check clear color,
box color, untouched exterior, occlusion by an owned cleared depth plane and
visibility after depth clear. Drawing a farther box over a nearer box verifies
that placeholders do not write depth. The SDK's Sync API does not expose depth
readback; this lab reports depth behavior through rasterized color, not a depth
pixel dump. Any Init, compilation or readback failure fails the job.

A new name-mask test converts a synthetic Android-format alpha bitmap into a
64-byte pitched linear A8R8G8B8 SDK texture and prepares a detached, projected
quad above a synthetic marker. The actual WARP readback must verify opaque,
partial-alpha and transparent pixels, placement and depth occlusion. The initial immutable-resource test was
followed by fixed texture-slot reuse and the real production name submission
helper below; no claim of live camera or actual glyph rendering.
The SDK caches a same-address texture once per present: even a completed fence
does not establish safe reuse for different name bytes in the same present.
The production game bridge now invokes this helper with independently checked
camera and ticket scope; this lab cannot establish that those checks pass live.

The next WARP test reserves three fixed texture slots before the first draw.
Each occupies at most 196608 data bytes plus its header. Identical masks can
reuse a slot; changed bytes must be rejected within the same present even after
fences. Independent slots must have distinct data addresses. After the actual
threaded SDK Present and a completed queue fence, a same-size changed mask is
uploaded with MarkDirty to the exact same address and verified by readback,
without new guest allocations. Only after backend teardown are slots freed.
Android Vulkan source also uses a once-per-present address-keyed cache, but
WARP does not establish its live rendering or the original game's allocation
ordering. The original source now stages a lifecycle adapter, but the live
Android backend is not run here.

The name pixel checks now call the actual production SubmitModNameQuad and
ModNameVertexUploadKernel, not a manually retained vertex buffer. Two distinct
synthetic peer labels draw at separate horizontal edges in the same owned
view. The projected anchors remain on-screen and inside their full fitted
labels, with unchanged depth, width and UV; anchors outside the viewport
are rejected. The second peer's transparent and partial pixels must not borrow the first
peer's opaque mask. Rejected scope before allocation and after upload must
not draw. Seven completed draws plus one post-upload rejection must release
all eight vertex header/data pairs, with no busy free, quarantine, leaked
guest allocation or changed input State. These checks do not run the original
game, JNI, Android font rasterization or Vulkan.

Artifacts contain only synthetic test diagnostics, pin/deviation metadata and
licenses. No game image, generated guest source, APK, binary, owner log, save or
secret is fetched or uploaded. Passing this lab establishes neither BLACK's live
camera nor a visible remote body, Android rendering, shared gameplay or co-op.
