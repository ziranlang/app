import { native } from "ziran";

// Optional application lifecycle messages. Rendering and services stay with
// the embedding host; identification does not prepare or open the app.
export const protocol = 0x41505031,
  minimumApi = 1;
export const modes = { identify: 1, frame: 2, command: 3, save: 4, back: 5 };

export interface Identity {
  id: string;
  name: string;
  icon: string;
}

export interface Request {
  mode: number;
  language?: string;
  command?: string;
}

export interface Response {
  code: number;
  reply?: string;
  identity?: Identity;
  minimumApi?: number;
}

export interface Application {
  identity: Identity;
  locale?: (language: string) => void;
  frame: () => string | undefined;
  save: () => boolean;
  back: () => boolean;
  command: (command: string) => string;
}

const dispatchApplication = native("app.dispatch") as (
  app: Application,
  request: Request,
  protocol: number,
  minimumApi: number,
  modes: {
    identify: number;
    frame: number;
    command: number;
    save: number;
    back: number;
  }
) => Response;

export function dispatch(app: Application, request: Request): Response {
  return dispatchApplication(app, request, protocol, minimumApi, modes);
}
