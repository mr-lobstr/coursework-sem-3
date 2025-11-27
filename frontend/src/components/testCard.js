import { Trophy, Clock, Repeat } from 'lucide-react';
import '../components-styles/testCard.css';

export default function TestCard({ test, onOpen }) {
    const from = new Date(test.available_from);
    const until = new Date(test.available_until);

    const format = (d) =>
        d.toLocaleDateString('ru-RU', {
            day: 'numeric',
            month: 'long',
            year: 'numeric'
        }) +
        ', ' +
        d.toLocaleTimeString('ru-RU', {
            hour: '2-digit',
            minute: '2-digit'
        });

    return (
        <div className="test-card" onClick={onOpen}>
            <div className="test-card-header">
                <div className="test-card-title">{test.name}</div>
            </div>

            <div className="test-card-info-horizontal">
                <div className="test-info-inline">
                    <Trophy size={18} className="info-icon green" />
                    <span>{test.max_points}</span>
                </div>

                <div className="separator">•</div>

                <div className="test-info-inline">
                    <Clock size={18} className="info-icon blue" />
                    <span>{test.duration_limit}</span>
                </div>

                <div className="separator">•</div>

                <div className="test-info-inline">
                    <Repeat size={18} className="info-icon green" />
                    <span>{test.attempts_limit}</span>
                </div>
            </div>


            <div className="test-card-dates">
                {format(from)} — {format(until)}
            </div>
        </div>
    );
}
