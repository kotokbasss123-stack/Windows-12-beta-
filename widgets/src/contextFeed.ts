export interface MeetingHint {
  title: string;
  inMinutes: number;
}

export interface ContextEvent {
  kind: "meeting" | "mail" | "weather" | "file";
  weight: number;
  summary: string;
}

export class ContextFeed {
  private events: ContextEvent[] = [];

  push(event: ContextEvent): void {
    this.events.push(event);
  }

  top(n: number): ContextEvent[] {
    return [...this.events]
      .sort((a, b) => b.weight - a.weight)
      .slice(0, n);
  }

  static from(meeting: MeetingHint | null, unread: number, rainInHours: number | null): ContextFeed {
    const feed = new ContextFeed();
    if (meeting) {
      feed.push({
        kind: "meeting",
        weight: 100 - meeting.inMinutes,
        summary: `через ${meeting.inMinutes} минут: ${meeting.title}`,
      });
    }
    if (unread > 0) {
      feed.push({ kind: "mail", weight: 40 + unread, summary: `${unread} непрочитанных` });
    }
    if (rainInHours !== null) {
      feed.push({
        kind: "weather",
        weight: 30,
        summary: `через ${rainInHours} часа дождь, возьми зонт`,
      });
    }
    return feed;
  }
}
