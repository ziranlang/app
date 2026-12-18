// Generated from the ZX01 image descriptor table.
export declare function linkStore(...args: any[]): any;

export declare function installedLinks(...args: any[]): any;

export declare function sessionChange(...args: any[]): any;

export declare function canEditSession(...args: any[]): any;

export declare function roundSeconds(...args: any[]): any;

export const installedLinksEndpoints: {
  describeLinks: string;
  links: string;
  editLink: string;
  editLinkResult: string;
  openLink: string;
};
export const linkEndpoints: {
  describeLinks: string;
  links: string;
  editLink: string;
  editLinkResult: string;
  openLink: string;
};
export const installedLinksContract: { name: string; version: number };
export const linkVersion: number;
export const linkCapability: string;

export declare function createLinkService(...args: any[]): any;

export declare function createLinkRegistry(...args: any[]): any;

export declare function encodeLinkOpen(...args: any[]): any;

export declare function encodeLinkEdit(...args: any[]): any;

export declare function decodeLinkReceipt(...args: any[]): any;

export declare function decodeLinkRead(...args: any[]): any;

export declare function replyStatus(...args: any[]): any;

export declare function validLinks(...args: any[]): any;

export declare function validLinkName(...args: any[]): any;
