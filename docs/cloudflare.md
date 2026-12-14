# Host hongkongtwinthegame

The [Workers configuration](../cloudflare/wrangler.jsonc) targets only `hongkongtwinthegame.elmeriniemi.com`. Cloudflare serves the compiled game and the browser simulates and draws the city. The hosting machine and temporary tunnel can be offline after deployment.

The target is **public**. Anyone who visits can download the WebAssembly, JavaScript and runtime assets. The game asks search engines to skip indexing. This provides no authentication. The configuration disables the extra workers.dev address and preview URLs. The Git repository, source tree, personal files and raw map imports stay outside the upload directory.

## Prepare the build

Run these commands from the repository root with the Emscripten toolchain available. If an up-to-date web build already exists, skip the first command and use its directory as the argument to the packager.

```sh
./tools/build-web.sh build-web
python3 tools/package-cloudflare.py build-web
python3 tools/package-cloudflare.py build-web --verify
```

The packager replaces the generated directory `dist/hongkongtwinthegame/` and the matching ZIP. It checks every entry in both against the build. Upload only that directory or ZIP. The offline single-file edition, raw build folder and source tree are unsuitable upload targets.

The first visit transfers about 260 MB before compression. World data is split into blocks up to 4 MiB, below the [25 MiB per-file limit](https://developers.cloudflare.com/workers/platform/limits/). Five transfers run concurrently. The loader retries failed transfers and checks SHA-256 on HTTPS and localhost. Content hashes in the filenames let the browser reuse unchanged blocks. JavaScript and Wasm share a versioned directory. The [response headers](../cloudflare/_headers) tell browsers to revalidate the launcher and cache versioned assets for a year.

## Test and deploy

The following commands use Node.js 22.19 or newer and the tested Wrangler version. The dry run and local test work without a Cloudflare account.

```sh
npx --yes wrangler@4.173.1 deploy --dry-run --config cloudflare/wrangler.jsonc
npx --yes wrangler@4.173.1 dev --local --config cloudflare/wrangler.jsonc --port 8787
```

Open `http://127.0.0.1:8787/?safe=1` for the low-memory launcher. To run the browser check from a second terminal, install Playwright Core and a compatible browser. Set `CHROMIUM` to an installed browser executable if needed. The test simulates an interrupted transfer and corrupt block in the test page, then walks in Mong Kok and fast travels to Central.

```sh
node tests/web-static.cjs 'http://127.0.0.1:8787/?safe=1' shots/cloudflare --faults
python3 tests/serve-web.py build-web
```

The touch tests launch at Macchina, drive the car, switch to drone mode, search for Central, rotate the screen and find 旺角 in the MTR directory. Chromium also injects two simultaneous contacts for movement, camera control and pinch zoom. The WebKit test uses its own tap events. Run these with Playwright Core and the matching browser executables. On a headless Linux machine, use `xvfb-run -a` for WebKit.

```sh
node tests/web-touch.cjs 'http://127.0.0.1:8787/' shots/touch
BROWSER=webkit node tests/web-touch.cjs 'http://127.0.0.1:8787/?safe=1' shots/touch-webkit
```

For production, sign in to the Cloudflare account that manages `elmeriniemi.com`. Use the device option when working remotely. Check the target name and domain before deploying. Leave any unrelated DNS records or existing services in place.

```sh
npx --yes wrangler@4.173.1 login --device --scopes account:read user:read zone:read workers_scripts:write workers_routes:write
npx --yes wrangler@4.173.1 deploy --config cloudflare/wrangler.jsonc
```

Cloudflare [Custom Domains](https://developers.cloudflare.com/workers/configuration/routing/custom-domains/) handles DNS and TLS. No external origin, worker script, R2 bucket or Git authorisation is needed. The game uses [Workers Static Assets](https://developers.cloudflare.com/workers/static-assets/billing-and-limitations/). After the domain is active, check the normal address and the `?safe=1` link. Browser saves belong to the origin, so saves from a temporary tunnel stay on its original hostname.

## Dashboard alternative

The ZIP also works with [Pages Direct Upload](https://developers.cloudflare.com/pages/get-started/direct-upload/). Create a Pages project called `hongkongtwinthegame`, upload the ZIP and use the project's [Custom domains](https://developers.cloudflare.com/pages/configuration/custom-domains/) screen to attach the hostname. Pages also assigns a public pages.dev address. Choose one platform for this hostname. A DNS record alone does not attach it to a Pages project.
