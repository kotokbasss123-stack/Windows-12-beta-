import type { MeetingHint } from "./contextFeed.js";

export interface CalendarTileModel {
  render(feed: { nextMeeting: MeetingHint | null }): string;
}

export const calendarTile: CalendarTileModel = {
  render({ nextMeeting }) {
    return nextMeeting
      ? `через ${nextMeeting.inMinutes} минут: ${nextMeeting.title}`
      : "встреч нет";
  },
};
