import React from 'react';
import PropTypes from 'prop-types';
import '../components-styles/errorMessage.css';

export default function ErrorMessage({ message, onClose }) {
    if (!message) return null;

    console.error('error:', message);

    return (
        <div className="error-overlay">
            <div className="error-panel">
                <div className="error-header">
                    <h2>Ошибка</h2>
                </div>
                <div className="error-content">
                    {typeof message === 'string' ? message : JSON.stringify(message)}
                </div>
                <div className="error-actions">
                    <button
                        type="button"
                        className="error-ok-btn"
                        onClick={onClose}
                    >
                        ОК
                    </button>
                </div>
            </div>
        </div>
    );
}

ErrorMessage.propTypes = {
    message: PropTypes.string,
    onClose: PropTypes.func.isRequired,
};
