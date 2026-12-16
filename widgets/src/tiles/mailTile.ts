export interface MailTileModel {
  render(feed: { unread: number; senders: string[] }): string;
}

export const mailTile: MailTileModel = {
  render({ unread, senders }) {
    return unread === 0 ? "всё прочитано" : `${unread} непрочитанных, от ${senders.join(", ")}`;
  },
};
