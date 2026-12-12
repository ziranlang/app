export function zx_app_dispatch(
  app: unknown,
  request: unknown,
  code: unknown,
  minimum_api: unknown,
  modes: unknown
): unknown;

export function zx_app_launchers(transport: unknown, packages: unknown): unknown;

export function zx_app_launch(transport: unknown, package_name: unknown): unknown;

export function zx_app_list_installed(
  transport: unknown,
  contract: unknown,
  revision: unknown
): unknown;

export function zx_app_request_installed(
  transport: unknown,
  id: unknown,
  api: unknown,
  request: unknown
): unknown;

export function zx_app_request_contract(
  transport: unknown,
  app: unknown,
  contract: unknown,
  revision: unknown,
  request: unknown,
  foreground: unknown
): unknown;

export function zx_app_invoke_contract(
  transport: unknown,
  app: unknown,
  contract: unknown,
  revision: unknown,
  request: unknown,
  foreground: unknown
): unknown;

export function zx_app_installed_api(text: unknown, id: unknown): unknown;
